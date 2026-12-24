/* Run and Debug for the web IDE, laid out like VS Code: breakpoints in the
 * gutter (conditions, hit counts, logpoints), a floating toolbar, the Variables,
 * Watch, Call Stack and Breakpoints views, a Debug Console and values on hover.
 * It is a Debug Adapter Protocol client of dap-adapter.js, which drives
 * bgdi-debug.js as tools/bgdi-dap drives bgdi-debug for VS Code.
 *
 * host:
 *   currentPath()            project path in the editor
 *   open(path)               shows a project file
 *   isSource(path)           true for files that can hold breakpoints
 *   compileDebug()           compiles with -g; resolves with the DCB path or null
 *   startVm(program)         starts bgdi-debug --debug; returns { send, pause, kill }
 *   stopVm()                 removes the interpreter
 *   log(text, error)         IDE terminal
 *   sessionChanged(active)   a session started or ended */

import { DebugAdapter } from './dap-adapter.js';

const $ = (id) => document.getElementById(id);

function el(tag, props = {}, ...children) {
  const node = document.createElement(tag);
  for (const [k, v] of Object.entries(props)) {
    if (k === 'class') node.className = v;
    else if (k.startsWith('on')) node.addEventListener(k.slice(2), v);
    else if (v !== undefined && v !== null && v !== false) node.setAttribute(k, v === true ? '' : v);
  }
  for (const c of children.flat(Infinity)) if (c != null && c !== '') node.append(c);
  return node;
}

const icon = (name, extra = '') => el('span', { class: `codicon codicon-${name} ${extra}`.trim(), 'aria-hidden': 'true' });

// A DAP client over an adapter in the page.
class Client {
  constructor(adapter, onEvent) {
    this.seq = 1;
    this.pending = new Map();
    adapter.onMessage = (packet) => {
      if (packet.type === 'response') {
        const p = this.pending.get(packet.request_seq);
        if (!p) return;
        this.pending.delete(packet.request_seq);
        if (packet.success) p.resolve(packet.body || {});
        else p.reject(new Error(packet.message || packet.command + ' failed'));
      } else if (packet.type === 'event') {
        // Deliver after the current request settles, as a transport would.
        queueMicrotask(() => onEvent(packet.event, packet.body || {}));
      }
    };
    this.adapter = adapter;
  }

  request(command, args = {}) {
    const seq = this.seq++;
    return new Promise((resolve, reject) => {
      this.pending.set(seq, { resolve, reject });
      this.adapter.handle({ type: 'request', seq, command, arguments: args });
    });
  }

  cancelAll(message) {
    for (const p of this.pending.values()) p.reject(new Error(message));
    this.pending.clear();
  }
}

export function createDebugger(monaco, editor, host) {
  // ---- state

  // path → [{ line, condition, hitCondition, logMessage, enabled, verified, message, deco }]
  const breakpoints = new Map();
  const dataBreakpoints = []; // { dataId, description, enabled }
  const watches = [];
  let breakOnErrors = true;
  let session = null; // { client, state: 'starting'|'running'|'stopped', threadId, frames, frameId, ... }
  let bpDecorations = editor.createDecorationsCollection();
  let lineDecorations = editor.createDecorationsCollection();
  let hintDecoration = editor.createDecorationsCollection();
  let decoratedPath = null;
  const bpSync = new Map(); // path → timer

  // ---- breakpoints in the editor

  const listFor = (path) => {
    if (!breakpoints.has(path)) breakpoints.set(path, []);
    return breakpoints.get(path);
  };

  function bpGlyph(bp) {
    const kind = bp.logMessage ? 'debug-breakpoint-log' : bp.condition || bp.hitCondition ? 'debug-breakpoint-conditional' : 'debug-breakpoint';
    if (!bp.enabled) return `codicon codicon-${kind === 'debug-breakpoint' ? 'debug-breakpoint-disabled' : kind} bp-glyph bp-disabled`;
    if (session && bp.verified === false) return `codicon codicon-${kind === 'debug-breakpoint' ? 'debug-breakpoint-unverified' : kind} bp-glyph bp-unverified`;
    return `codicon codicon-${kind} bp-glyph`;
  }

  function bpHover(bp) {
    const parts = [];
    if (bp.logMessage) parts.push('Log Message: ' + bp.logMessage);
    if (bp.condition) parts.push('Expression: ' + bp.condition);
    if (bp.hitCondition) parts.push('Hit Count: ' + bp.hitCondition);
    if (bp.message) parts.push(bp.message);
    if (!bp.enabled) parts.push('Disabled');
    return parts.join('  \n') || 'Breakpoint';
  }

  function paintBreakpoints() {
    const path = host.currentPath();
    const model = editor.getModel();
    decoratedPath = path;
    if (!model || !host.isSource(path)) {
      bpDecorations.clear();
      return;
    }
    const list = breakpoints.get(path) || [];
    const lines = model.getLineCount();
    for (const bp of list) bp.line = Math.min(Math.max(1, bp.line), lines);
    bpDecorations.set(list.map((bp) => ({
      range: new monaco.Range(bp.line, 1, bp.line, 1),
      options: {
        glyphMarginClassName: bpGlyph(bp),
        glyphMarginHoverMessage: { value: bpHover(bp) },
        stickiness: monaco.editor.TrackedRangeStickiness.NeverGrowsWhenTypingAtEdges
      }
    })));
  }

  // Edits move breakpoints with their lines, as decorations do.
  function trackEdits() {
    const path = host.currentPath();
    if (path !== decoratedPath) return;
    const list = breakpoints.get(path);
    if (!list || !list.length) return;
    const ranges = bpDecorations.getRanges();
    let moved = false;
    list.forEach((bp, i) => {
      const line = ranges[i] ? ranges[i].startLineNumber : bp.line;
      if (line !== bp.line) {
        bp.line = line;
        moved = true;
      }
    });
    // Two breakpoints on one line after a deletion: keep the first.
    const seen = new Set();
    const kept = list.filter((bp) => !seen.has(bp.line) && seen.add(bp.line));
    if (kept.length !== list.length) breakpoints.set(path, kept);
    if (moved || kept.length !== list.length) {
      paintBreakpoints();
      renderBreakpoints();
      scheduleSync(path);
    }
  }

  function setBreakpoint(path, line, props) {
    const list = listFor(path);
    const existing = list.find((bp) => bp.line === line);
    if (props === null) {
      if (existing) list.splice(list.indexOf(existing), 1);
    } else if (existing) Object.assign(existing, props);
    else list.push({ line, condition: '', hitCondition: '', logMessage: '', enabled: true, verified: undefined, ...props });
    list.sort((a, b) => a.line - b.line);
    if (path === host.currentPath()) paintBreakpoints();
    renderBreakpoints();
    scheduleSync(path);
  }

  function toggleBreakpoint(line, path = host.currentPath()) {
    if (!host.isSource(path)) return;
    const existing = (breakpoints.get(path) || []).find((bp) => bp.line === line);
    setBreakpoint(path, line, existing ? null : {});
  }

  // ---- breakpoint widget (VS Code's inline editor for conditions and logpoints)

  let widget = null;

  function closeWidget() {
    if (widget) widget.remove();
    widget = null;
  }

  function editBreakpoint(line, mode) {
    const path = host.currentPath();
    const bp = (breakpoints.get(path) || []).find((b) => b.line === line);
    closeWidget();
    editor.revealLineInCenterIfOutsideViewport(line);
    const pos = editor.getScrolledVisiblePosition({ lineNumber: line, column: 1 });
    if (!pos) return;
    const kind = el('select', { 'aria-label': 'Breakpoint type' },
      el('option', { value: 'condition' }, 'Expression'),
      el('option', { value: 'hitCondition' }, 'Hit Count'),
      el('option', { value: 'logMessage' }, 'Log Message'));
    const field = el('input', { type: 'text', spellcheck: 'false' });
    const hints = {
      condition: 'Break when the expression is true, e.g. hp < 0. Enter to accept, Esc to cancel.',
      hitCondition: 'Break when the hit count is N, ==N, >=N or %N. Enter to accept, Esc to cancel.',
      logMessage: 'Message to log; {expression} is replaced by its value. Enter to accept, Esc to cancel.'
    };
    const values = { condition: bp?.condition || '', hitCondition: bp?.hitCondition || '', logMessage: bp?.logMessage || '' };
    const show = () => {
      field.placeholder = hints[kind.value];
      field.value = values[kind.value];
    };
    kind.value = mode || (bp?.logMessage ? 'logMessage' : bp?.hitCondition && !bp?.condition ? 'hitCondition' : 'condition');
    show();
    kind.addEventListener('change', () => {
      show();
      field.focus();
    });
    field.addEventListener('input', () => { values[kind.value] = field.value; });
    field.addEventListener('keydown', (e) => {
      if (e.key === 'Escape') {
        e.preventDefault();
        closeWidget();
        editor.focus();
      }
      if (e.key === 'Enter') {
        e.preventDefault();
        values[kind.value] = field.value;
        const props = {
          condition: values.condition.trim(),
          hitCondition: values.hitCondition.trim(),
          logMessage: values.logMessage.trim()
        };
        if (!bp && !props.condition && !props.hitCondition && !props.logMessage) {
          closeWidget();
          editor.focus();
          return;
        }
        setBreakpoint(path, line, { ...props, enabled: true });
        closeWidget();
        editor.focus();
      }
    });
    widget = el('div', { class: 'bp-widget' }, kind, field);
    const host_ = editor.getDomNode();
    widget.style.top = (pos.top + pos.height) + 'px';
    widget.style.left = (editor.getLayoutInfo().contentLeft) + 'px';
    host_.appendChild(widget);
    field.focus();
  }

  // ---- context menu

  let menu = null;
  function closeMenu() {
    if (menu) menu.remove();
    menu = null;
  }
  function openMenu(x, y, items) {
    closeMenu();
    menu = el('div', { class: 'dbg-menu', role: 'menu' },
      items.map((item) => item === '-' ? el('div', { class: 'dbg-menu-sep' }) :
        el('button', { type: 'button', role: 'menuitem', onclick: () => { closeMenu(); item.run(); } }, item.label)));
    document.body.appendChild(menu);
    const rect = menu.getBoundingClientRect();
    menu.style.left = Math.min(x, window.innerWidth - rect.width - 8) + 'px';
    menu.style.top = Math.min(y, window.innerHeight - rect.height - 8) + 'px';
  }
  document.addEventListener('pointerdown', (e) => {
    if (menu && !menu.contains(e.target)) closeMenu();
  }, true);
  document.addEventListener('keydown', (e) => {
    if (e.key === 'Escape') closeMenu();
  });

  function gutterMenu(line, x, y) {
    const path = host.currentPath();
    const bp = (breakpoints.get(path) || []).find((b) => b.line === line);
    const items = bp
      ? [
          { label: 'Remove Breakpoint', run: () => setBreakpoint(path, line, null) },
          { label: 'Edit Breakpoint…', run: () => editBreakpoint(line) },
          { label: bp.enabled ? 'Disable Breakpoint' : 'Enable Breakpoint', run: () => setBreakpoint(path, line, { enabled: !bp.enabled }) }
        ]
      : [
          { label: 'Add Breakpoint', run: () => setBreakpoint(path, line, {}) },
          { label: 'Add Conditional Breakpoint…', run: () => editBreakpoint(line, 'condition') },
          { label: 'Add Logpoint…', run: () => editBreakpoint(line, 'logMessage') }
        ];
    openMenu(x, y, items);
  }

  // ---- editor events

  const { MouseTargetType } = monaco.editor;
  const onGutter = (target) => target.type === MouseTargetType.GUTTER_GLYPH_MARGIN || target.type === MouseTargetType.GUTTER_LINE_NUMBERS;

  editor.onMouseDown((ev) => {
    if (!onGutter(ev.target) || !ev.target.position || !host.isSource(host.currentPath())) return;
    if (ev.target.type === MouseTargetType.GUTTER_LINE_NUMBERS && !ev.event.rightButton) return;
    ev.event.preventDefault();
    ev.event.stopPropagation();
    const line = ev.target.position.lineNumber;
    if (ev.event.rightButton) gutterMenu(line, ev.event.posx, ev.event.posy);
    else toggleBreakpoint(line);
  });
  editor.onContextMenu((ev) => {
    if (onGutter(ev.target)) ev.event.preventDefault();
  });
  editor.onMouseMove((ev) => {
    const t = ev.target;
    if (t.type !== MouseTargetType.GUTTER_GLYPH_MARGIN || !t.position || !host.isSource(host.currentPath())) {
      hintDecoration.clear();
      return;
    }
    const line = t.position.lineNumber;
    if ((breakpoints.get(host.currentPath()) || []).some((bp) => bp.line === line)) {
      hintDecoration.clear();
      return;
    }
    hintDecoration.set([{ range: new monaco.Range(line, 1, line, 1), options: { glyphMarginClassName: 'codicon codicon-debug-breakpoint bp-hint' } }]);
  });
  editor.onMouseLeave(() => hintDecoration.clear());
  editor.onDidChangeModelContent(() => {
    trackEdits();
    closeWidget();
  });

  // ---- sync with the adapter

  // Typing moves breakpoints often: send them after a pause, or before the
  // program resumes (flushSync), whichever comes first.
  function scheduleSync(path) {
    if (!session || session.state === 'starting') return;
    clearTimeout(bpSync.get(path));
    bpSync.set(path, setTimeout(() => {
      bpSync.delete(path);
      syncBreakpoints(path);
    }, 150));
  }

  async function flushSync() {
    const paths = [...bpSync.keys()];
    for (const path of paths) {
      clearTimeout(bpSync.get(path));
      bpSync.delete(path);
    }
    for (const path of paths) await syncBreakpoints(path);
  }

  async function syncBreakpoints(path) {
    if (!session) return;
    const s = session;
    const list = (breakpoints.get(path) || []).filter((bp) => bp.enabled);
    try {
      const body = await s.client.request('setBreakpoints', {
        source: { path, name: path.split('/').pop() },
        breakpoints: list.map((bp) => {
          const b = { line: bp.line };
          if (bp.condition) b.condition = bp.condition;
          if (bp.hitCondition) b.hitCondition = bp.hitCondition;
          if (bp.logMessage) b.logMessage = bp.logMessage;
          return b;
        })
      });
      (body.breakpoints || []).forEach((r, i) => {
        list[i].verified = r.verified;
        list[i].message = r.message || '';
        list[i].id = r.id;
      });
    } catch (err) {
      for (const bp of list) {
        bp.verified = false;
        bp.message = err.message;
      }
    }
    if (path === host.currentPath()) paintBreakpoints();
    renderBreakpoints();
  }

  async function syncDataBreakpoints() {
    if (!session || session.state !== 'stopped') return;
    try {
      const body = await session.client.request('setDataBreakpoints', {
        breakpoints: dataBreakpoints.filter((d) => d.enabled).map((d) => ({ dataId: d.dataId, accessType: 'write' }))
      });
      const enabled = dataBreakpoints.filter((d) => d.enabled);
      (body.breakpoints || []).forEach((r, i) => {
        enabled[i].verified = r.verified;
        enabled[i].message = r.message || '';
      });
    } catch (err) {
      consoleLine(err.message, 'error');
    }
    renderBreakpoints();
  }

  // ---- session

  function setToolbar() {
    const bar = $('debug-toolbar');
    bar.hidden = !session;
    if (!session) return;
    const stopped = session.state === 'stopped';
    const running = session.state === 'running';
    $('dbg-continue').hidden = running;
    $('dbg-pause').hidden = !running;
    for (const id of ['dbg-continue', 'dbg-next', 'dbg-step-in', 'dbg-step-out', 'dbg-step-back', 'dbg-reverse']) $(id).disabled = !stopped;
    $('dbg-pause').disabled = !running;
    $('debug-state').textContent = session.state === 'starting' ? 'Starting…'
      : stopped ? 'Paused on ' + (session.reason || 'step') : 'Running';
  }

  async function start() {
    if (session) {
      if (session.state === 'stopped') return command('continue');
      return;
    }
    closeWidget();
    const program = await host.compileDebug();
    if (!program) return;
    clearConsole();
    showView('debug');
    let resolveConfigured;
    const configured = new Promise((r) => { resolveConfigured = r; });
    const adapter = new DebugAdapter({ startVm: (dcb, args) => host.startVm(dcb, args) });
    const s = { adapter, state: 'starting', threadId: 0, frameId: null, frames: [], threads: [], scopes: [], reason: '' };
    s.client = new Client(adapter, (name, body) => onEvent(s, name, body, resolveConfigured));
    session = s;
    host.sessionChanged(true);
    setToolbar();
    renderAll();
    consoleLine('Starting bgdi-debug --debug ' + program, 'info');
    try {
      await s.client.request('initialize', {
        clientID: 'bennugd-web-ide', adapterID: 'bennugd', linesStartAt1: true, columnsStartAt1: true,
        pathFormat: 'path', supportsVariableType: false
      });
      await s.client.request('launch', { program, stopOnEntry: false });
      await configured;
      if (session !== s) return;
      for (const path of breakpoints.keys()) await syncBreakpoints(path);
      await s.client.request('setExceptionBreakpoints', { filters: breakOnErrors ? ['runtime'] : [] });
      if (s.state === 'starting') s.state = 'running';
      setToolbar();
      await s.client.request('configurationDone');
    } catch (err) {
      if (session === s) {
        consoleLine(err.message, 'error');
        host.log('Debug: ' + err.message, true);
        end();
      }
    }
  }

  function end() {
    if (!session) return;
    const s = session;
    session = null;
    s.client.cancelAll('Debug session ended');
    host.stopVm();
    for (const list of breakpoints.values()) for (const bp of list) { bp.verified = undefined; bp.message = ''; }
    dataBreakpoints.length = 0;
    lineDecorations.clear();
    paintBreakpoints();
    setToolbar();
    renderAll();
    host.sessionChanged(false);
  }

  async function stop() {
    if (!session) return;
    const s = session;
    try {
      await Promise.race([s.client.request('disconnect', { terminateDebuggee: true }), new Promise((r) => setTimeout(r, 1000))]);
    } catch (e) { /* ending anyway */ }
    if (session === s) end();
  }

  async function restart() {
    await stop();
    await start();
  }

  async function command(name) {
    if (!session) return;
    const s = session;
    const needsStop = name !== 'pause';
    if (needsStop && s.state !== 'stopped') return;
    try {
      await flushSync();
      await s.client.request(name, { threadId: s.threadId });
    } catch (err) {
      consoleLine(err.message, 'error');
    }
  }

  function onEvent(s, name, body, configured) {
    if (session !== s) return;
    if (name === 'initialized') configured();
    else if (name === 'output') consoleLine(body.output.replace(/\n$/, ''), body.category === 'stderr' ? 'error' : body.category === 'stdout' ? 'stdout' : 'info');
    else if (name === 'continued') {
      s.state = 'running';
      s.frames = [];
      s.scopes = [];
      lineDecorations.clear();
      setToolbar();
      renderAll();
    } else if (name === 'stopped') onStopped(s, body);
    else if (name === 'exited') consoleLine('Program exited with code ' + body.exitCode, 'info');
    else if (name === 'terminated') end();
  }

  async function onStopped(s, body) {
    s.state = 'stopped';
    s.reason = body.reason;
    s.threadId = body.threadId;
    s.expanded = new Set([body.threadId]);
    setToolbar();
    if (body.reason === 'exception') {
      consoleLine('Exception: ' + (body.text || body.description || 'runtime error'), 'error');
    } else if (body.description) consoleLine(body.description, 'info');
    try {
      s.threads = (await s.client.request('threads')).threads || [];
      s.frames = (await s.client.request('stackTrace', { threadId: s.threadId })).stackFrames || [];
    } catch (err) {
      consoleLine(err.message, 'error');
      s.threads = [];
      s.frames = [];
    }
    s.otherFrames = new Map();
    await selectFrame(s.frames[0] || null, true);
  }

  async function selectFrame(frame, top) {
    const s = session;
    if (!s) return;
    s.frameId = frame ? frame.id : null;
    s.frameTop = !!top;
    s.scopes = [];
    if (frame) {
      try {
        const scopes = (await s.client.request('scopes', { frameId: frame.id })).scopes || [];
        for (const scope of scopes) {
          scope.children = (await s.client.request('variables', { variablesReference: scope.variablesReference })).variables || [];
        }
        s.scopes = scopes;
      } catch (err) {
        consoleLine(err.message, 'error');
      }
      revealFrame(frame, top);
    }
    await evaluateWatches();
    renderAll();
  }

  function revealFrame(frame, top) {
    if (!frame || !frame.source || !frame.line) return;
    const path = frame.source.path;
    if (path !== host.currentPath()) host.open(path);
    paintCurrentLine();
    editor.revealLineInCenterIfOutsideViewport(frame.line);
    if (top) editor.setPosition({ lineNumber: frame.line, column: 1 });
  }

  function currentFrame() {
    if (!session || session.state !== 'stopped') return null;
    return session.frames.find((f) => f.id === session.frameId)
      || [...(session.otherFrames || new Map()).values()].flat().find((f) => f.id === session.frameId) || null;
  }

  function paintCurrentLine() {
    const frame = currentFrame();
    if (!frame || !frame.source || frame.source.path !== host.currentPath() || !editor.getModel()) {
      lineDecorations.clear();
      return;
    }
    const line = Math.min(frame.line, editor.getModel().getLineCount());
    const top = session.frameTop;
    const fault = session.reason === 'exception';
    lineDecorations.set([{
      range: new monaco.Range(line, 1, line, 1),
      options: {
        isWholeLine: true,
        className: fault ? 'dbg-fault-line' : top ? 'dbg-current-line' : 'dbg-frame-line',
        glyphMarginClassName: `codicon codicon-${top ? 'debug-stackframe' : 'debug-stackframe-focused'} dbg-frame-glyph`,
        stickiness: monaco.editor.TrackedRangeStickiness.NeverGrowsWhenTypingAtEdges
      }
    }]);
  }

  // ---- watches, console, hover

  async function evaluate(expression, context) {
    const s = session;
    if (!s || s.state !== 'stopped') throw new Error('Not paused');
    const body = await s.client.request('evaluate', { expression, frameId: s.frameId ?? undefined, context });
    return body.result;
  }

  async function evaluateWatches() {
    for (const w of watches) {
      try {
        w.value = await evaluate(w.expression, 'watch');
        w.error = false;
      } catch (err) {
        w.value = session && session.state === 'stopped' ? err.message : 'not available';
        w.error = true;
      }
    }
  }

  monaco.languages.registerHoverProvider('bennu', {
    async provideHover(model, position) {
      if (!session || session.state !== 'stopped' || model !== editor.getModel()) return null;
      const word = model.getWordAtPosition(position);
      if (!word || !/^[A-Za-z_]/.test(word.word)) return null;
      // name, or object.name when the word follows a dot.
      const line = model.getLineContent(position.lineNumber);
      const before = line.slice(0, word.startColumn - 1).match(/([A-Za-z_][\w]*(?:\.[A-Za-z_][\w]*)*)\.\s*$/);
      const expression = (before ? before[1] + '.' : '') + word.word;
      try {
        const value = await evaluate(expression, 'hover');
        return {
          range: new monaco.Range(position.lineNumber, word.startColumn, position.lineNumber, word.endColumn),
          contents: [{ value: '`' + expression + '` = `' + value.replace(/`/g, "'") + '`' }]
        };
      } catch (e) {
        return null;
      }
    }
  });

  function clearConsole() {
    $('dbg-output').replaceChildren();
  }

  function consoleLine(text, kind = 'stdout') {
    const out = $('dbg-output');
    for (const line of String(text).split('\n')) out.append(el('div', { class: 'dbg-line dbg-' + kind }, line));
    while (out.childElementCount > 2000) out.firstChild.remove();
    out.scrollTop = out.scrollHeight;
  }

  async function repl(text) {
    if (!text.trim()) return;
    consoleLine('> ' + text, 'input');
    try {
      consoleLine(await evaluate(text, 'repl'), 'result');
    } catch (err) {
      consoleLine(err.message, 'error');
    }
  }

  // ---- views

  function section(id, title, actions, body, open = true) {
    const node = $(id);
    const was = node.dataset.open;
    const isOpen = was === undefined ? open : was === '1';
    node.dataset.open = isOpen ? '1' : '0';
    const head = el('div', { class: 'dbg-section-h', onclick: (e) => {
      if (e.target.closest('.dbg-action')) return;
      node.dataset.open = node.dataset.open === '1' ? '0' : '1';
      renderAll();
    } }, icon(isOpen ? 'chevron-down' : 'chevron-right'), el('span', {}, title), el('span', { class: 'dbg-actions' }, actions));
    node.replaceChildren(head, isOpen ? el('div', { class: 'dbg-section-b' }, body) : '');
  }

  function variableRow(v, scopeRef, depth) {
    const value = el('span', { class: 'dbg-value' + (/^"/.test(v.value) ? ' dbg-string' : '') }, v.value);
    const row = el('div', { class: 'dbg-row', style: `padding-left:${8 + depth * 12}px`, title: v.evaluateName || v.name },
      el('span', { class: 'dbg-name' }, v.name), el('span', { class: 'dbg-sep' }, ': '), value);
    row.addEventListener('dblclick', () => editVariable(row, value, v, scopeRef));
    row.addEventListener('contextmenu', (e) => {
      e.preventDefault();
      openMenu(e.clientX, e.clientY, [
        { label: 'Set Value', run: () => editVariable(row, value, v, scopeRef) },
        { label: 'Copy Value', run: () => navigator.clipboard?.writeText(v.value) },
        { label: 'Add to Watch', run: () => addWatch(v.evaluateName || v.name) },
        '-',
        { label: 'Break on Value Change', run: () => breakOnChange(v, scopeRef) }
      ]);
    });
    return row;
  }

  function editVariable(row, value, v, ref) {
    if (!session || session.state !== 'stopped') return;
    const input = el('input', { class: 'dbg-edit', value: v.value, spellcheck: 'false' });
    value.replaceWith(input);
    input.focus();
    input.select();
    let done = false;
    const finish = async (save) => {
      if (done) return;
      done = true;
      if (save && input.value !== v.value) {
        try {
          const body = await session.client.request('setVariable', { variablesReference: ref, name: v.name, value: input.value });
          v.value = body.value;
          await evaluateWatches();
        } catch (err) {
          consoleLine(err.message, 'error');
        }
      }
      renderAll();
    };
    input.addEventListener('keydown', (e) => {
      if (e.key === 'Enter') finish(true);
      if (e.key === 'Escape') finish(false);
    });
    input.addEventListener('blur', () => finish(true));
  }

  async function breakOnChange(v, ref) {
    if (!session || session.state !== 'stopped') return;
    try {
      const info = await session.client.request('dataBreakpointInfo', { variablesReference: ref, name: v.name });
      if (!info.dataId) throw new Error(info.description || 'Cannot watch this variable');
      if (!dataBreakpoints.some((d) => d.dataId === info.dataId)) dataBreakpoints.push({ dataId: info.dataId, description: info.description, enabled: true });
      await syncDataBreakpoints();
    } catch (err) {
      consoleLine(err.message, 'error');
    }
  }

  function renderVariables() {
    const s = session;
    let body;
    if (!s || s.state !== 'stopped') body = el('div', { class: 'dbg-empty' }, s ? 'Running' : 'Not debugging');
    else if (!s.scopes.length) body = el('div', { class: 'dbg-empty' }, 'No variables');
    else {
      s.open ||= new Set(['private', 'public', 'local']);
      body = s.scopes.map((scope) => {
        const open = s.open.has(scope.name);
        const head = el('div', { class: 'dbg-row dbg-scope', onclick: () => {
          if (open) s.open.delete(scope.name);
          else s.open.add(scope.name);
          renderAll();
        } }, icon(open ? 'chevron-down' : 'chevron-right'), el('span', {}, scope.name[0].toUpperCase() + scope.name.slice(1)),
        el('span', { class: 'dbg-count' }, String(scope.children.length)));
        return [head, open ? scope.children.map((v) => variableRow(v, scope.variablesReference, 1)) : []];
      });
    }
    section('dbg-variables', 'Variables', [], body);
  }

  function addWatch(expression) {
    const text = String(expression || '').trim();
    if (!text) return;
    watches.push({ expression: text, value: '', error: false });
    evaluateWatches().then(renderAll);
    showView('debug');
  }

  function renderWatch() {
    const input = el('input', { class: 'dbg-add', placeholder: 'Expression to watch', spellcheck: 'false' });
    input.addEventListener('keydown', (e) => {
      if (e.key === 'Enter') addWatch(input.value);
    });
    const rows = watches.map((w, i) => el('div', { class: 'dbg-row' },
      el('span', { class: 'dbg-name' }, w.expression), el('span', { class: 'dbg-sep' }, ': '),
      el('span', { class: 'dbg-value' + (w.error ? ' dbg-error' : '') }, w.value || (session ? '' : 'not available')),
      el('button', { type: 'button', class: 'dbg-x', title: 'Remove Expression', onclick: () => { watches.splice(i, 1); renderAll(); } }, icon('close'))));
    section('dbg-watch', 'Watch', [], [rows, input]);
  }

  async function expandThread(t) {
    const s = session;
    if (s.expanded.has(t.id)) {
      s.expanded.delete(t.id);
      renderAll();
      return;
    }
    s.expanded.add(t.id);
    if (t.id !== s.threadId && !s.otherFrames.has(t.id)) {
      try {
        s.otherFrames.set(t.id, (await s.client.request('stackTrace', { threadId: t.id })).stackFrames || []);
      } catch (err) {
        s.otherFrames.set(t.id, []);
        consoleLine(err.message, 'error');
      }
    }
    renderAll();
  }

  function renderStack() {
    const s = session;
    let body;
    if (!s || s.state !== 'stopped') body = el('div', { class: 'dbg-empty' }, s ? 'Running' : 'Not debugging');
    else {
      // The stopped process first, as VS Code lists the thread that stopped.
      const threads = [...s.threads].sort((a, b) => (b.id === s.threadId) - (a.id === s.threadId));
      body = threads.map((t) => {
        const open = s.expanded.has(t.id);
        const frames = t.id === s.threadId ? s.frames : s.otherFrames.get(t.id) || [];
        const head = el('div', { class: 'dbg-row dbg-thread', onclick: () => expandThread(t) },
          icon(open ? 'chevron-down' : 'chevron-right'), el('span', {}, t.name),
          t.id === s.threadId ? el('span', { class: 'dbg-badge' }, 'Paused on ' + s.reason) : '');
        const rows = open ? frames.map((f, i) => el('div', {
          class: 'dbg-row dbg-frame' + (f.id === s.frameId ? ' selected' : ''),
          onclick: () => selectFrame(f, t.id === s.threadId && i === 0)
        }, el('span', { class: 'dbg-name' }, f.name), el('span', { class: 'dbg-where' }, f.source ? f.source.name + ':' + f.line : ''))) : [];
        return [head, rows];
      });
    }
    section('dbg-stack', 'Call Stack', [], body);
  }

  function renderBreakpoints() {
    const rows = [];
    const errors = el('input', { type: 'checkbox', checked: breakOnErrors, onchange: async (e) => {
      breakOnErrors = e.target.checked;
      if (session && session.state !== 'starting') {
        try {
          await session.client.request('setExceptionBreakpoints', { filters: breakOnErrors ? ['runtime'] : [] });
        } catch (err) { consoleLine(err.message, 'error'); }
      }
    } });
    rows.push(el('label', { class: 'dbg-row' }, errors, el('span', {}, 'BennuGD runtime errors')));
    for (const [path, list] of breakpoints) {
      for (const bp of list) {
        const box = el('input', { type: 'checkbox', checked: bp.enabled, onchange: (e) => setBreakpoint(path, bp.line, { enabled: e.target.checked }) });
        const detail = bp.logMessage ? 'log: ' + bp.logMessage : [bp.condition, bp.hitCondition && 'hit ' + bp.hitCondition].filter(Boolean).join(', ');
        rows.push(el('div', {
          class: 'dbg-row' + (session && bp.verified === false ? ' dbg-unverified' : ''),
          title: bp.message || '',
          onclick: (e) => {
            if (e.target.closest('input, button')) return;
            if (path !== host.currentPath()) host.open(path);
            editor.revealLineInCenter(bp.line);
            editor.setPosition({ lineNumber: bp.line, column: 1 });
            editor.focus();
          }
        }, box, el('span', { class: 'dbg-name' }, path.split('/').pop()), el('span', { class: 'dbg-where' }, String(bp.line)),
        detail ? el('span', { class: 'dbg-detail' }, detail) : '',
        el('button', { type: 'button', class: 'dbg-x', title: 'Remove Breakpoint', onclick: () => setBreakpoint(path, bp.line, null) }, icon('close'))));
      }
    }
    for (const d of dataBreakpoints) {
      rows.push(el('div', { class: 'dbg-row' + (d.verified === false ? ' dbg-unverified' : ''), title: d.message || '' },
        el('input', { type: 'checkbox', checked: d.enabled, onchange: (e) => { d.enabled = e.target.checked; syncDataBreakpoints(); } }),
        icon('debug-breakpoint-data'), el('span', { class: 'dbg-name' }, d.description), el('span', { class: 'dbg-where' }, 'on change'),
        el('button', { type: 'button', class: 'dbg-x', title: 'Remove Breakpoint', onclick: () => { dataBreakpoints.splice(dataBreakpoints.indexOf(d), 1); syncDataBreakpoints(); renderAll(); } }, icon('close'))));
    }
    const removeAll = el('button', { type: 'button', class: 'dbg-action', title: 'Remove All Breakpoints', onclick: () => {
      for (const path of [...breakpoints.keys()]) {
        breakpoints.set(path, []);
        scheduleSync(path);
      }
      dataBreakpoints.length = 0;
      syncDataBreakpoints();
      paintBreakpoints();
      renderAll();
    } }, icon('close-all'));
    section('dbg-breakpoints', 'Breakpoints', [removeAll], rows);
  }

  function renderAll() {
    renderVariables();
    renderWatch();
    renderStack();
    renderBreakpoints();
    paintCurrentLine();
  }

  function showView(name) {
    const debug = name === 'debug';
    $('files').hidden = debug;
    $('explorer-tools').hidden = debug;
    $('debug-view').hidden = !debug;
    $('tab-explorer').classList.toggle('active', !debug);
    $('tab-debug').classList.toggle('active', debug);
  }

  function showPanel(name) {
    const consoleOn = name === 'console';
    $('term').hidden = consoleOn;
    $('debug-console').hidden = !consoleOn;
    $('tab-terminal').classList.toggle('active', !consoleOn);
    $('tab-console').classList.toggle('active', consoleOn);
    if (consoleOn) $('dbg-input').focus();
    window.dispatchEvent(new Event('resize'));
  }

  // ---- wiring

  $('tab-explorer').onclick = () => showView('explorer');
  $('tab-debug').onclick = () => showView('debug');
  $('tab-terminal').onclick = () => showPanel('terminal');
  $('tab-console').onclick = () => showPanel('console');
  $('dbg-start').onclick = () => start();
  $('dbg-continue').onclick = () => command('continue');
  $('dbg-pause').onclick = () => command('pause');
  $('dbg-next').onclick = () => command('next');
  $('dbg-step-in').onclick = () => command('stepIn');
  $('dbg-step-out').onclick = () => command('stepOut');
  $('dbg-step-back').onclick = () => command('stepBack');
  $('dbg-reverse').onclick = () => command('reverseContinue');
  $('dbg-restart').onclick = () => restart();
  $('dbg-stop').onclick = () => stop();
  $('dbg-input').addEventListener('keydown', (e) => {
    if (e.key !== 'Enter') return;
    const text = e.target.value;
    e.target.value = '';
    repl(text);
  });

  // VS Code's default keys.
  const keys = (e) => {
    if (e.key === 'F5' && e.shiftKey && (e.ctrlKey || e.metaKey)) return restart();
    if (e.key === 'F5' && e.shiftKey) return stop();
    if (e.key === 'F5') return start();
    if (e.key === 'F6') return command('pause');
    if (e.key === 'F9') return toggleBreakpoint(editor.getPosition().lineNumber);
    if (e.key === 'F10') return command('next');
    if (e.key === 'F11' && e.shiftKey) return command('stepOut');
    if (e.key === 'F11') return command('stepIn');
    return false;
  };
  window.addEventListener('keydown', (e) => {
    if (!['F5', 'F6', 'F9', 'F10', 'F11'].includes(e.key)) return;
    if (e.key === 'F9' && !editor.hasTextFocus()) return;
    e.preventDefault();
    e.stopPropagation();
    keys(e);
  }, true);

  setToolbar();
  renderAll();

  return {
    start,
    stop,
    // The IDE shows another file: repaint its breakpoints and the current line.
    opened() {
      closeWidget();
      paintBreakpoints();
      paintCurrentLine();
    },
    // The interpreter's output while debugging.
    vmLines(lines) {
      if (session) for (const line of lines) session.adapter.vmLine(line);
    },
    vmPrint(text) {
      if (session) session.adapter.vmLine(text);
    },
    vmExit(code) {
      if (session) session.adapter.vmExit(code);
    },
    active: () => !!session,
    // A file was renamed or removed in the project.
    renamed(from, to) {
      if (!breakpoints.has(from)) return;
      if (to) breakpoints.set(to, breakpoints.get(from));
      breakpoints.delete(from);
      renderBreakpoints();
    }
  };
}
