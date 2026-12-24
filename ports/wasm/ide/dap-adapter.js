/* A Debug Adapter Protocol server for bgdi-debug.js in the page: a port of the
 * standard part of tools/bgdi-dap/session.h (the div-ide "bennuStudio"
 * extensions are not ported). It speaks DAP to the editor and the @dbg line
 * protocol (doc/ide.md) to the interpreter.
 *
 * host.startVm(program, args) starts bgdi-debug --debug on a DCB compiled with -g
 * and returns { send(line), pause(), kill() }; the host then calls vmLine(text)
 * for every line the interpreter prints and vmExit(code) when it ends.
 * Paths are project paths, as bgdc.wasm stores them in the DCB. */

import { Expression, Rule, display, interpolate, lookup, upper } from './dap-expression.js';

const State = { Initial: 0, Ready: 1, Configuring: 2, Running: 3, Stopped: 4, Finished: 5 };

const normalize = (path) => {
  const parts = [];
  for (const p of String(path || '').replace(/\\/g, '/').split('/')) {
    if (!p || p === '.') continue;
    if (p === '..') parts.pop();
    else parts.push(p);
  }
  return parts.join('/');
};

const emptyStop = () => ({
  active: 0, selected: 0, path: '', line: 0, manual: false, fault: '', depth: 0,
  stepTarget: false, sourceHit: false, rejected: false, blocked: false,
  armed: new Set(), changed: new Set(), processes: new Map(), stack: [], scopes: {}
});

export class DebugAdapter {
  constructor(host) {
    this.host = host;
    this.onMessage = () => {}; // responses and events for the client
    this.state = State.Initial;
    this.sequence = 1;
    this.nextId = 1;
    this.lineBase = 1;
    this.vm = null;
    this.stop = emptyStop();
    this.incoming = emptyStop();
    this.locations = new Map(); // path key → Map(line → path as in the DCB)
    this.points = new Map();    // path key → Map(line → [Rule])
    this.references = new Map();
    this.breakOnFault = true;
    this.frameIds = new Map();
    this.variables = new Map();
    this.scopeLists = new Map();
    this.handles = new Map();
    this.targets = new Map();
    this.dataRules = new Map();
    this.entry = false;
    this.pausePending = false;
    this.updating = false;
    this.action = 'c';
    this.waiter = null; // the inspect() waiting for a snapshot
    this.queue = Promise.resolve();
  }

  // ---- messages

  send(packet) {
    packet.seq = this.sequence++;
    this.onMessage(packet);
  }

  event(name, body = {}) {
    this.send({ type: 'event', event: name, body });
  }

  output(text, category = 'console') {
    if (text) this.event('output', { category, output: text });
  }

  answer(request, body = {}, error = '') {
    const reply = { type: 'response', request_seq: request.seq, command: request.command, success: !error };
    if (error) reply.message = error;
    else reply.body = body;
    this.send(reply);
  }

  // Requests are handled one at a time, in order.
  handle(request) {
    this.queue = this.queue.then(() => this.request(request)).catch(() => {});
    return this.queue;
  }

  // ---- interpreter

  finish(code) {
    if (this.state === State.Finished) return;
    if (this.vm) this.vm.kill();
    this.vm = null;
    this.state = State.Finished;
    if (this.waiter) {
      this.waiter.reject(new Error('Interpreter exited during inspection (' + code + ')'));
      this.waiter = null;
    }
    this.event('exited', { exitCode: code });
    this.event('terminated');
  }

  vmExit(code) {
    if (this.vm) this.finish(code);
  }

  // One line from the interpreter. Only E completes a snapshot.
  vmLine(text) {
    if (this.waiter) {
      if (text === '@dbg\tLINES' && this.waiter.command === 'l') {
        const waiter = this.waiter;
        this.waiter = null;
        waiter.resolve(null);
        return;
      }
      if (this.record(text)) {
        const waiter = this.waiter;
        this.waiter = null;
        const result = this.incoming;
        this.incoming = emptyStop();
        waiter.resolve(result);
      }
      return;
    }
    try {
      if (this.record(text)) {
        this.stop = this.incoming;
        this.incoming = emptyStop();
        this.stopped(false);
      }
    } catch (err) {
      this.output(err.message + '\n');
      this.finish(1);
    }
  }

  record(text) {
    if (!text.startsWith('@dbg\t')) {
      this.output(text + '\n', 'stdout');
      return false;
    }
    const fields = text.split('\t').slice(1);
    const tag = fields.shift();
    const inc = this.incoming;
    if (tag === 'E') return true;
    if (tag === 'STEP') inc.stepTarget = true;
    if (tag === 'H') inc.sourceHit = true;
    if (tag === 'X' || tag === 'Y') inc.rejected = true;
    if (tag === 'M') inc.manual = true;
    if (!fields.length) return false;
    if (tag === 'K') inc.depth = Number(fields[0]);
    if (tag === 'R' && fields[0] === 'blocked') inc.blocked = true;
    if (tag === 'POINT') inc.armed.add(fields[0]);
    if (tag === 'D' && fields.length === 3) inc.changed.add(fields.join(':'));
    if (tag === 'FAULT') inc.fault = fields[0];
    if (tag === 'B' && fields.length === 2) {
      inc.path = fields[0];
      inc.line = Number(fields[1]);
    }
    if (tag === 'C' && fields.length === 3) {
      inc.active = Number(fields[0]);
      inc.selected = Number(fields[2]);
    }
    if (tag === 'P' && fields.length === 3) inc.processes.set(Number(fields[1]), fields[0]);
    if (tag === 'F' && fields.length === 4) inc.stack.push({ name: fields[0], pid: Number(fields[1]), path: fields[2], line: Number(fields[3]) });
    if (tag === 'V' && fields.length >= 3) {
      const [scope, name, ...value] = fields;
      (inc.scopes[scope] ||= []).push({ name, evaluateName: scope + '.' + name, value: value.join('\t'), variablesReference: 0 });
    }
    if (tag === 'LINE' && fields.length === 2) {
      const key = normalize(fields[1]);
      if (!this.locations.has(key)) this.locations.set(key, new Map());
      this.locations.get(key).set(Number(fields[0]), fields[1]);
    }
    return false;
  }

  // Sends command and resolves with the next snapshot (null for "l").
  inspect(command = '', timeout = 15000) {
    if (!this.vm) return Promise.reject(new Error('No active debug session'));
    return new Promise((resolve, reject) => {
      const timer = setTimeout(() => {
        if (this.waiter && this.waiter.timer === timer) this.waiter = null;
        reject(new Error('Timed out waiting for bgdi-debug'));
      }, timeout);
      this.waiter = {
        command,
        timer,
        resolve: (v) => { clearTimeout(timer); resolve(v); },
        reject: (e) => { clearTimeout(timer); reject(e); }
      };
      if (command) this.vm.send(command);
    });
  }

  async launch(a) {
    if (this.state !== State.Ready) throw new Error('Initialize before launching one program per session');
    if (!a.program) throw new Error('Expected a DCB compiled with -g');
    this.entry = !!a.stopOnEntry;
    this.vm = this.host.startVm(a.program, a.args || []);
    // The first statement pauses; loading bgdi-debug.wasm can take a while.
    this.stop = await this.inspect('', 120000);
    if (!this.stop.fault) await this.inspect('l');
    this.state = State.Configuring;
  }

  resumeCommand(mode) {
    let command = mode + '\t';
    for (const [path, lines] of this.points) {
      for (const line of lines.keys()) command += line + ':' + this.locations.get(path).get(line) + '\t';
    }
    if (command.length >= 65536) throw new Error('Too many breakpoints for the interpreter');
    return command;
  }

  resume(mode) {
    // bgdi-debug exits with 1 when a faulted process resumes. In the browser that
    // exit() does not stop the main loop, so end the session here, as it ends on
    // the desktop.
    if (this.stop.fault) {
      this.finish(1);
      return;
    }
    this.vm.send(this.resumeCommand(mode));
    this.action = mode;
    this.state = State.Running;
    this.invalidate();
  }

  invalidate() {
    this.frameIds.clear();
    this.variables.clear();
    this.scopeLists.clear();
    this.handles.clear();
    this.references.clear();
  }

  async select(pid) {
    const snapshot = await this.inspect('f ' + pid);
    if (snapshot.selected !== pid) throw new Error('Process no longer available');
    return snapshot;
  }

  context(a) {
    if (a.frameId == null) return this.stop.active;
    if (!this.frameIds.has(a.frameId)) throw new Error('Unknown or expired frame');
    return this.frameIds.get(a.frameId);
  }

  async scopesOf(pid) {
    return pid === this.stop.active ? this.stop.scopes : (await this.select(pid)).scopes;
  }

  async evaluate(a) {
    const scopes = await this.scopesOf(this.context(a));
    const value = new Expression(a.expression, scopes).run();
    return { result: display(value), variablesReference: 0 };
  }

  async target(a) {
    const ref = a.variablesReference || 0;
    if (!ref) {
      const pid = this.context(a);
      const found = lookup(await this.scopesOf(pid), a.name);
      if (found) return { pid, scope: found.scope, name: found.variable.name };
    } else {
      if (!this.references.has(ref)) throw new Error('Expired variable reference');
      const { pid, scope } = this.references.get(ref);
      for (const v of this.variables.get(ref)) {
        if (upper(v.name) === upper(a.name)) return { pid, scope, name: v.name };
      }
    }
    throw new Error('Unknown variable: ' + a.name);
  }

  static key(t) {
    return (t.scope === 'global' ? 0 : t.pid) + ':' + t.scope + ':' + t.name;
  }

  static command(t, mode) {
    return mode + '\t' + t.scope + '\t' + t.name + '\t';
  }

  async edit(a) {
    if (this.stop.fault) throw new Error('Cannot edit a faulted process');
    const t = await this.target(a);
    if (t.scope === 'local') throw new Error('Runtime locals are read-only');
    let value = String(a.value);
    if (value.length >= 2 && value[0] === '"' && value[value.length - 1] === '"') value = JSON.parse(value);
    if (/[\r\n\t\0]/.test(value)) throw new Error('Control characters are not supported');
    await this.select(t.pid);
    const updated = await this.inspect(DebugAdapter.command(t, 'e') + value);
    this.stop.depth = updated.depth;
    if (updated.rejected) throw new Error('Invalid value or read-only variable');
    // All frames share the global scope. Keep live references coherent.
    const values = updated.scopes[t.scope] || [];
    if (t.scope === 'global' || t.pid === this.stop.active) this.stop.scopes[t.scope] = values;
    for (const [ref, owner] of this.references) {
      if (owner.scope === t.scope && (t.scope === 'global' || owner.pid === t.pid)) this.variables.set(ref, values);
    }
    const v = values.find((x) => x.name === t.name);
    if (!v) throw new Error('Edited variable unavailable');
    return { value: v.value, variablesReference: 0 };
  }

  async dataInfo(a) {
    try {
      const t = await this.target(a);
      const key = DebugAdapter.key(t);
      this.targets.set(key, t);
      return { dataId: key, description: t.scope + '.' + t.name, accessTypes: ['write'], canPersist: false };
    } catch (err) {
      return { dataId: null, description: err.message };
    }
  }

  async toggle(id) {
    const t = this.targets.get(id);
    await this.select(t.scope === 'global' ? this.stop.active : t.pid);
    const updated = await this.inspect(DebugAdapter.command(t, 'd'));
    this.stop.armed = updated.armed;
    return !updated.rejected;
  }

  async setDataBreakpoints(a) {
    if (this.stop.fault) throw new Error('Cannot change watches after a fatal exception');
    const wanted = new Map();
    const list = a.breakpoints || [];
    const results = [];
    for (const b of list) {
      const key = b.dataId;
      const item = { verified: false };
      try {
        if (!this.targets.has(key)) throw new Error('Request dataBreakpointInfo for this variable first');
        const t = this.targets.get(key);
        if (t.scope !== 'global' && !this.stop.processes.has(t.pid)) throw new Error('Process has exited');
        if ((b.accessType || 'write') !== 'write') throw new Error('Only writes are supported');
        if (wanted.has(key)) throw new Error('Duplicate data breakpoint');
        if (wanted.size >= 32) throw new Error('The VM supports 32 data breakpoints');
        const id = this.dataRules.has(key) ? this.dataRules.get(key).id : this.nextId++;
        wanted.set(key, new Rule(id, b));
        item.id = id;
      } catch (err) {
        item.message = err.message;
      }
      results.push(item);
    }
    // DAP replaces the whole set. The VM toggles one typed location at a time.
    for (const id of [...this.stop.armed]) if (!wanted.has(id) && this.targets.has(id)) await this.toggle(id);
    for (let i = 0; i < list.length; i++) {
      const item = results[i];
      if (item.id == null) continue;
      const id = list[i].dataId;
      if (!this.stop.armed.has(id)) await this.toggle(id);
      if (this.stop.armed.has(id)) item.verified = true;
      else {
        item.message = 'VM rejected this data breakpoint';
        wanted.delete(id);
      }
    }
    this.dataRules = wanted;
    return { breakpoints: results };
  }

  hits(backwards) {
    const result = { ids: [], data: false, error: '' };
    const test = (rule, data) => {
      try {
        if (!rule.matches(this.stop.scopes, backwards)) return;
        if (rule.logpoint) {
          if (!backwards) this.output(interpolate(rule.log, this.stop.scopes) + '\n');
          return;
        }
      } catch (err) {
        result.error = 'Breakpoint ' + rule.id + ': ' + err.message;
        this.output(result.error + '\n');
        if (rule.logpoint) return;
      }
      result.ids.push(rule.id);
      result.data ||= data;
    };
    const file = this.points.get(normalize(this.stop.path));
    if (file && file.has(this.stop.line)) for (const rule of file.get(this.stop.line)) test(rule, false);
    for (const key of this.stop.changed) if (this.dataRules.has(key)) test(this.dataRules.get(key), true);
    return result;
  }

  announce(reason, hit, detail = '') {
    this.state = State.Stopped;
    const info = { reason, threadId: this.stop.active, allThreadsStopped: true };
    if (hit.ids.length) info.hitBreakpointIds = hit.ids;
    if (detail) info.description = detail;
    if (this.stop.fault) info.text = this.stop.fault;
    this.pausePending = this.updating = false;
    this.event('stopped', info);
  }

  stopped(initial) {
    if (this.stop.fault) {
      if (this.breakOnFault) this.announce('exception', { ids: [] }, this.stop.fault);
      else this.resume('c');
      return;
    }
    const hit = this.hits(false);
    if (hit.ids.length) this.announce(hit.data ? 'data breakpoint' : 'breakpoint', hit, hit.error);
    else if (initial && this.entry) this.announce('entry', hit);
    else if (this.pausePending || (this.stop.manual && !this.updating)) this.announce('pause', hit);
    else if (initial || this.updating) {
      this.updating = false;
      this.resume(this.action);
    } else if (this.stop.sourceHit || (!this.stop.stepTarget && this.stop.changed.size)) {
      // Preserve pending step-over/out targets across filtered stops.
      this.vm.send('r');
    } else this.announce('step', hit);
  }

  async reverse(request, a, until) {
    if (a.threadId !== this.stop.active) throw new Error('Reverse the active process');
    if (this.stop.fault || this.stop.depth < 2) throw new Error('No earlier reversible statement in this process');
    let hit;
    do {
      const prior = await this.inspect('b');
      if (prior.blocked || prior.depth >= this.stop.depth) throw new Error('VM refused to rewind');
      for (const [key] of this.dataRules) {
        const t = this.targets.get(key);
        if (t.scope !== 'global' && t.pid !== this.stop.active) continue;
        const name = t.scope + '.' + t.name;
        const old = lookup(this.stop.scopes, name);
        const now = lookup(prior.scopes, name);
        if (old && now && old.variable.value !== now.variable.value) prior.changed.add(key);
      }
      this.stop = prior;
      this.invalidate();
      hit = this.hits(true);
    } while (until && !hit.ids.length && this.stop.depth > 1);
    this.answer(request);
    this.event('continued', { threadId: this.stop.active, allThreadsContinued: true });
    if (until && hit.ids.length) this.announce(hit.data ? 'data breakpoint' : 'breakpoint', hit, hit.error);
    else this.announce('step', { ids: [] }, until ? 'Start of reversible history' : '');
  }

  setBreakpoints(a) {
    const file = normalize(a.source.path);
    const current = this.points.get(file) || new Map();
    const replacement = new Map();
    const result = [];
    for (const b of a.breakpoints || []) {
      const requested = b.line;
      if (requested < this.lineBase || requested > 16777215) throw new Error('Invalid breakpoint line');
      const line = requested - this.lineBase + 1;
      const item = { verified: false, line: requested };
      try {
        if (!this.locations.has(file) || !this.locations.get(file).has(line)) throw new Error('No executable statement at this location');
        const index = replacement.has(line) ? replacement.get(line).length : 0;
        const id = current.has(line) && index < current.get(line).length ? current.get(line)[index].id : this.nextId++;
        const rule = new Rule(id, b);
        if (!replacement.has(line)) replacement.set(line, []);
        replacement.get(line).push(rule);
        item.verified = true;
        item.id = id;
      } catch (err) {
        item.message = err.message;
      }
      result.push(item);
    }
    this.points.set(file, replacement);
    try {
      this.resumeCommand('c');
      if (this.state === State.Running && !this.updating && !this.pausePending) {
        this.vm.pause();
        this.updating = true;
      }
    } catch (err) {
      this.points.set(file, current);
      throw err;
    }
    return { breakpoints: result };
  }

  async stackTrace(a) {
    const thread = a.threadId;
    if (!this.stop.processes.has(thread)) throw new Error('Unknown process');
    const stack = thread === this.stop.active ? this.stop.stack : (await this.inspect('i ' + thread)).stack;
    const start = Math.max(0, a.startFrame || 0);
    const limit = a.levels || 0;
    const frames = [];
    for (let i = start; i < stack.length && (limit <= 0 || i - start < limit); i++) {
      const f = stack[i];
      if (!this.handles.has(f.pid)) this.handles.set(f.pid, this.nextId++);
      const id = this.handles.get(f.pid);
      this.frameIds.set(id, f.pid);
      const frame = { id, name: f.name, line: f.line ? f.line + this.lineBase - 1 : 0, column: 1 };
      if (f.path) {
        const path = normalize(f.path);
        frame.source = { name: path.split('/').pop(), path };
      }
      frames.push(frame);
    }
    return { stackFrames: frames, totalFrames: stack.length };
  }

  async scopes(frame) {
    if (!this.frameIds.has(frame)) throw new Error('Unknown or expired frame');
    if (this.scopeLists.has(frame)) return this.scopeLists.get(frame);
    const pid = this.frameIds.get(frame);
    const selected = pid === this.stop.selected ? this.stop : await this.inspect('f ' + pid);
    if (selected.selected !== pid) throw new Error('Frame is no longer available');
    const list = [];
    for (const [name, values] of Object.entries(selected.scopes)) {
      const id = this.nextId++;
      this.variables.set(id, values);
      this.references.set(id, { pid, scope: name });
      list.push({ name, variablesReference: id, namedVariables: values.length, expensive: false });
    }
    const body = { scopes: list };
    this.scopeLists.set(frame, body);
    return body;
  }

  async request(r) {
    const cmd = r.command;
    try {
      const a = r.arguments || {};
      let body = {};
      if (cmd === 'initialize') {
        if (this.state !== State.Initial) throw new Error('Already initialized');
        this.lineBase = a.linesStartAt1 === false ? 0 : 1;
        this.state = State.Ready;
        body = {
          supportsConfigurationDoneRequest: true,
          supportsTerminateRequest: true,
          supportsConditionalBreakpoints: true,
          supportsHitConditionalBreakpoints: true,
          supportsLogPoints: true,
          supportsDataBreakpoints: true,
          supportsSetVariable: true,
          supportsEvaluateForHovers: true,
          supportsStepBack: true,
          supportsExceptionInfoRequest: true,
          exceptionBreakpointFilters: [{ filter: 'runtime', label: 'BennuGD runtime errors', default: true }]
        };
      } else if (cmd === 'disconnect' || cmd === 'terminate') {
        this.answer(r);
        if (this.vm) this.finish(0);
        return;
      } else if (cmd === 'launch') {
        await this.launch(a);
        this.answer(r);
        this.event('initialized');
        return;
      } else if (!this.vm) throw new Error('No active debug session');
      else if (cmd === 'setBreakpoints') body = this.setBreakpoints(a);
      else if (cmd === 'setExceptionBreakpoints') {
        this.breakOnFault = false;
        const filters = [];
        for (const filter of a.filters || []) {
          const valid = filter === 'runtime';
          this.breakOnFault ||= valid;
          filters.push({ verified: valid });
        }
        body = { breakpoints: filters };
      } else if (cmd === 'setDataBreakpoints' && (this.state === State.Stopped || this.state === State.Configuring)) {
        body = await this.setDataBreakpoints(a);
      } else if (cmd === 'dataBreakpointInfo' && (this.state === State.Stopped || this.state === State.Configuring)) {
        body = await this.dataInfo(a);
      } else if (cmd === 'configurationDone') {
        if (this.state !== State.Configuring) throw new Error('Unexpected configurationDone');
        this.answer(r);
        try {
          this.stopped(true);
        } catch (err) {
          this.output(err.message + '\n');
          this.finish(1);
        }
        return;
      } else if (cmd === 'threads') {
        body = { threads: [...this.stop.processes].map(([pid, name]) => ({ id: pid, name: name + ' (' + pid + ')' })) };
      } else if (cmd === 'pause') {
        if (this.state !== State.Running) throw new Error('Program is not running');
        if (!this.pausePending && !this.updating) this.vm.pause();
        this.pausePending = true;
      } else if (this.state !== State.Stopped) throw new Error('Program must be stopped');
      else if (cmd === 'evaluate') body = await this.evaluate(a);
      else if (cmd === 'setVariable') body = await this.edit(a);
      else if (cmd === 'stepBack' || cmd === 'reverseContinue') {
        await this.reverse(r, a, cmd === 'reverseContinue');
        return;
      } else if (cmd === 'exceptionInfo') {
        if (!this.stop.fault || a.threadId !== this.stop.active) throw new Error('No runtime exception in this process');
        const trace = this.stop.stack.map((f) => f.name + ' at ' + f.path + ':' + f.line + '\n').join('');
        body = {
          exceptionId: 'BennuGD.RuntimeError',
          description: this.stop.fault,
          breakMode: 'unhandled',
          details: { message: this.stop.fault, typeName: 'RuntimeError', stackTrace: trace }
        };
      } else if (cmd === 'stackTrace') body = await this.stackTrace(a);
      else if (cmd === 'scopes') body = await this.scopes(a.frameId);
      else if (cmd === 'variables') {
        if (!this.variables.has(a.variablesReference)) throw new Error('Unknown or expired variable reference');
        body = { variables: this.variables.get(a.variablesReference) };
      } else if (cmd === 'continue' || cmd === 'next' || cmd === 'stepIn' || cmd === 'stepOut') {
        if (cmd !== 'continue' && a.threadId !== this.stop.active) throw new Error('Step the active process');
        this.resume({ continue: 'c', next: 'o', stepIn: 's', stepOut: 'u' }[cmd]);
        if (cmd === 'continue') body.allThreadsContinued = true;
        this.answer(r, body);
        this.event('continued', { threadId: this.stop.active, allThreadsContinued: true });
        return;
      } else throw new Error('Unsupported request: ' + cmd);
      this.answer(r, body);
    } catch (err) {
      if (cmd === 'launch' && this.state === State.Ready) {
        if (this.vm) this.vm.kill();
        this.vm = null;
        this.locations.clear();
        this.incoming = emptyStop();
      }
      this.answer(r, {}, err.message);
    }
  }
}
