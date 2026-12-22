#!/usr/bin/env node
// One stdio DAP client, one authenticated loopback WebSocket, one live game.
'use strict';
const {WebSocketServer, WebSocket} = require('ws');
const crypto = require('node:crypto');
const path = require('node:path');

let sequence = 0, buffer = Buffer.alloc(0), root, listener, peer, timer, ended = false;
const pending = new Map();
function send(packet) {
    const data = Buffer.from(JSON.stringify({...packet, seq: ++sequence}));
    process.stdout.write('Content-Length: ' + data.length + '\r\n\r\n');
    process.stdout.write(data);
}
function event(event, body = {}) { send({type:'event', event, body}); }
function reply(r, body = {}, message) {
    send({type:'response', request_seq:r.seq, command:r.command, success:!message, body, message});
}
function finish(message) {
    if (ended) return;
    ended = true;
    clearTimeout(timer);
    for (const r of pending.values()) reply(r, {}, message || 'Browser disconnected');
    pending.clear();
    if (message) event('output', {category:'stderr', output:message+'\n'});
    event('terminated');
    if (!peer) listener?.close();
    peer?.close();
    process.stdin.destroy();
    // Some clients retain the stdin pipe after disconnect. Flush DAP first.
    process.stdout.end(() => process.exit(0));
}

function relative(file) {
    const name = path.relative(root, path.resolve(root,file));
    if (!name || path.isAbsolute(name) || name.split(path.sep).includes('..') || /[\0\r\n\t]/.test(name))
        throw Error('Source outside webRoot');
    return name.split(path.sep).join('/');
}
function receive(data) {
    const packet = JSON.parse(data);
    if (packet.type === 'event') {
        if (packet.event === 'terminated') return finish();
        if (['continued','exited','stopped','output'].includes(packet.event)) {
            if (packet.event === 'output')
                return event('output',{category:'console',output:String(packet.body.output)});
            event(packet.event, packet.body);
        }
    } else if (packet.type === 'response') {
        const r = pending.get(packet.request_seq);
        if (!r || r.command !== packet.command) return;
        pending.delete(r.seq);
        if (packet.success && r.command === 'stackTrace') {
            for (const frame of packet.body.stackFrames) {
                try {
                    const file = relative(frame.source.path);
                    frame.source = {name:path.basename(file),path:path.resolve(root,file)};
                } catch { delete frame.source; }
            }
        }
        reply(r, packet.body, packet.success ? undefined : packet.message || 'Request failed');
    }
}
function attach(r) {
    if (listener) return reply(r,{},'Already attaching');
    root = path.resolve(r.arguments?.webRoot || process.cwd());
    const secret = crypto.randomBytes(24).toString('hex');
    pending.set(r.seq, r);
    listener = new WebSocketServer({
        host:'127.0.0.1',port:0,path:'/dap',maxPayload:8*1024*1024,
        verifyClient({req,origin}) {
            if (peer || ended || req.headers.host !== '127.0.0.1:'+listener.address()?.port ||
                req.headers['sec-websocket-protocol'] !== 'div-'+secret) return false;
            try {
                const url = new URL(origin);
                return url.protocol === 'https:' ||
                    (url.protocol === 'http:' && ['localhost','127.0.0.1','[::1]'].includes(url.hostname));
            } catch { return false; }
        }
    });
    listener.on('error', e => finish(e.message));
    listener.on('listening', () => {
        const code = listener.address().port+'.'+secret;
        if (process.argv.includes('--vscode')) event('bennu/pair',{code});
        else process.stderr.write('div-ide pairing code: '+code+'\n');
        timer = setTimeout(() => finish('Pairing expired. Start a new attach session.'), 120000);
    });
    listener.on('connection', ws => {
        clearTimeout(timer);
        peer = ws;
        listener.close();
        ws.on('error', () => finish('Browser connection lost'));
        ws.on('close', () => finish());
        ws.on('message', data => {
            try { receive(data); } catch { finish('Invalid browser packet'); }
        });
        pending.delete(r.seq);
        reply(r);
        event('initialized');
    });
}
function request(r) {
    if (ended || r.type !== 'request') return;
    if (r.command === 'initialize')
        return reply(r, {
            supportsConfigurationDoneRequest:true, supportsEvaluateForHovers:true,
            supportsSetVariable:true, supportsConditionalBreakpoints:true,
            supportsHitConditionalBreakpoints:true, supportsLogPoints:true,
            supportsDataBreakpoints:true, supportsStepBack:true, supportsExceptionInfoRequest:true
        });
    if (r.command === 'attach') return attach(r);
    if (r.command === 'disconnect' || r.command === 'terminate') {
        reply(r);
        return finish();
    }
    if (peer?.readyState !== WebSocket.OPEN) return reply(r,{},'Pair a browser first');
    const args = r.arguments || {};
    if (r.command === 'setBreakpoints') {
        try { args.source = {path:relative(args.source.path)}; }
        catch (e) {
            return reply(r,{breakpoints:(args.breakpoints || []).map(() => ({verified:false,message:e.message}))});
        }
    }
    pending.set(r.seq,r);
    peer.send(JSON.stringify(r));
}

process.stdin.on('data', chunk => {
    buffer = Buffer.concat([buffer,chunk]);
    try {
        while (!ended) {
            const end = buffer.indexOf('\r\n\r\n');
            if (end > 4096 || (end < 0 && buffer.length > 4096)) throw Error('Header too large');
            if (end < 0) break;
            const size = Number(/^Content-Length: *(\d+)$/im.exec(buffer.toString('ascii',0,end))?.[1]);
            if (!size || size > 8*1024*1024) throw Error('Invalid packet length');
            if (buffer.length < end+4+size) break;
            const packet = JSON.parse(buffer.subarray(end+4,end+4+size));
            buffer = buffer.subarray(end+4+size);
            request(packet);
        }
    } catch (e) { finish(e.message); }
});
process.stdin.on('end', () => finish());
