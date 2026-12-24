/* Queries over a bgdc --symbols report (doc/lsp.md), as tools/bgdc-lsp answers them.
 * Lines are 1-based, columns are 0-based string indexes; there is no Monaco here. */

export const KEYWORDS = [
  'program', 'import', 'include', 'const', 'global', 'local', 'public', 'private', 'declare',
  'process', 'function', 'begin', 'end', 'type', 'struct', 'if', 'elseif', 'else', 'switch',
  'case', 'default', 'loop', 'while', 'repeat', 'until', 'for', 'from', 'to', 'step', 'break',
  'continue', 'return', 'frame', 'clone', 'yield', 'onexit', 'onerror', 'on', 'exit', 'error',
  'resume', 'next', 'goto', 'jmp', 'call', 'and', 'or', 'xor', 'not', 'band', 'bor', 'bxor',
  'bnot', 'sizeof', 'offset', 'pointer', 'dup', 'int', 'dword', 'word', 'byte', 'short', 'char',
  'string', 'float', 'signed', 'unsigned', 'debug'
];

const isWordChar = (c) => !!c && (/[A-Za-z0-9_]/.test(c) || c.charCodeAt(0) >= 0x80);
const isWordStart = (c) => !!c && /[A-Za-z_]/.test(c);

export function wordAt(text, index) {
  let start = index;
  let end = index;
  while (start > 0 && isWordChar(text[start - 1])) start--;
  while (end < text.length && isWordChar(text[end])) end++;
  return { word: text.slice(start, end), start, end };
}

// The column of name as a whole word in text, case ignored; -1 if absent.
function findWord(text, name) {
  const hay = text.toUpperCase();
  const wanted = name.toUpperCase();
  for (let i = hay.indexOf(wanted); i >= 0; i = hay.indexOf(wanted, i + 1)) {
    if (!isWordChar(hay[i - 1]) && !isWordChar(hay[i + wanted.length])) return i;
  }
  return -1;
}

// A report path or name as a project path: "/src/game.prg" and "./src/game.prg" → "src/game.prg".
function projectPath(path) {
  const parts = [];
  for (const p of String(path || '').replace(/\\/g, '/').split('/')) {
    if (!p || p === '.') continue;
    if (p === '..') parts.pop();
    else parts.push(p);
  }
  return parts.join('/');
}

const scoped = (s) => s.kind === 'param' || s.kind === 'private' || s.kind === 'public';

// Documentation of module functions: functions.json (doc/lsp.md), by name, then
// by parameter types as a signature spells them ("int, string").
let functionDocs = new Map();

export function setFunctionDocs(json) {
  const docs = new Map();
  const overloads = (list) => new Map(list.map((o) => [(o.params || []).map((p) => p.type).join(', '), o]));
  for (const [name, value] of Object.entries(json || {})) if (Array.isArray(value)) docs.set(name, overloads(value));
  functionDocs = docs;
}

const signatureTypes = (s) => {
  const paren = s.signature.indexOf('(');
  return paren < 0 ? '' : s.signature.slice(paren + 1, -1);
};

const docOf = (s) => (s.kind === 'sysproc' && functionDocs.get(s.name)?.get(signatureTypes(s))) || null;

// The description, parameters ([name, about]) and result of a function, as Markdown.
function docMarkdown(doc, params, returns) {
  let text = doc || '';
  const list = params.map(([name, about]) => '\n- `' + name + '`' + (about ? ' — ' + about : '')).join('');
  if (list) text += (text ? '\n' : '') + list;
  if (returns) text += (text ? '\n\n' : '') + 'Returns: ' + returns;
  return text;
}

const overloadMarkdown = (d) => docMarkdown(d.doc, (d.params || []).map((p) => [p.name, p.doc]), d.returns);

export class Analysis {
  // report: the parsed JSON; root: the project path compiled; readText(path) gives a file's text.
  constructor(report, root, readText) {
    this.root = root;
    this.readText = readText;
    this.complete = !!report.complete;
    this.modules = report.modules || [];
    this.lineCache = new Map();
    this.files = (report.files || []).map((f) => projectPath(f.path || f.name));
    if (!this.files.length) this.files.push(root);
    const fileOf = (index) => (index >= 0 && index < this.files.length ? this.files[index] : '');
    this.symbols = (report.symbols || []).map((s) => ({
      name: s.name || '',
      kind: s.kind || '',
      type: s.type || '',
      container: s.container || '',
      module: s.module || '',
      value: s.value == null ? '' : String(s.value),
      signature: s.signature || '',
      line: s.line || 0,
      end: s.end || 0,
      defined: s.defined !== false,
      path: fileOf(s.file == null ? -1 : s.file)
    }));
    // Exports of modules the program does not import, for auto-import.
    this.available = (report.available || []).map((s) => ({
      name: s.name || '',
      kind: s.kind || '',
      type: s.type || '',
      container: '',
      module: s.module || '',
      value: s.value == null ? '' : String(s.value),
      signature: s.signature || '',
      line: 0,
      end: 0,
      defined: true,
      path: ''
    }));
    this.diagnostics = (report.diagnostics || []).map((d) => {
      let path = fileOf(d.file == null ? -1 : d.file);
      let message = d.message || '';
      let line = d.line || 0;
      if (!path) {
        // An import list or a module: reported on the main source.
        path = root;
        if (d.path) message += ' (' + d.path + ')';
        line = 1;
      }
      return { error: d.severity !== 'warning', path, line, message, token: d.token || '' };
    });
  }

  includes(path) {
    return this.files.includes(path);
  }

  lineText(path, line) {
    if (!this.lineCache.has(path)) this.lineCache.set(path, String(this.readText(path) || '').split(/\r?\n/));
    const lines = this.lineCache.get(path);
    return line >= 1 && line <= lines.length ? lines[line - 1] : '';
  }

  // The name as written at its declaration, and where.
  site(s) {
    if (!s.path) return { name: s.name.toLowerCase(), line: 0, start: 0, end: 0 };
    const text = this.lineText(s.path, s.line);
    const at = findWord(text, s.name);
    if (at < 0) return { name: s.name.toLowerCase(), line: s.line, start: 0, end: text.length };
    return { name: text.slice(at, at + s.name.length), line: s.line, start: at, end: at + s.name.length };
  }

  displayName(s) {
    return this.site(s).name;
  }

  // The process, function or main block around a line, by name.
  scopeAt(path, line) {
    let best = '';
    let bestLine = 0;
    for (const s of this.symbols) {
      if (s.kind === 'scope' && s.path === path && s.line <= line && line <= s.end && s.line >= bestLine) {
        best = s.name;
        bestLine = s.line;
      }
    }
    if (best) return best;
    // Not compiled to its END yet (an error inside it): the last one above.
    for (const s of this.symbols) {
      if ((s.kind === 'process' || s.kind === 'function') && s.path === path && s.line <= line && s.line >= bestLine) {
        best = s.name;
        bestLine = s.line;
      }
    }
    return best;
  }

  // Declarations of name visible at (path, line), best first; afterDot puts members first.
  lookup(name, path, line, afterDot = false) {
    const wanted = name.toUpperCase();
    const scope = this.scopeAt(path, line);
    const local = [];
    const global = [];
    const members = [];
    for (const s of this.symbols) {
      if (s.name !== wanted || s.kind === 'scope') continue;
      if (scoped(s)) {
        if (s.container === scope) local.push(s);
      } else if (s.kind === 'member') members.push(s);
      else global.push(s);
    }
    // Source symbols before module ones; a defined process before its declaration.
    const rank = (s) => (s.path ? 0 : 2) + (s.defined ? 0 : 1);
    global.sort((a, b) => rank(a) - rank(b));
    const result = [...local, ...global];
    if (!result.length || afterDot) result.unshift(...members);
    return result;
  }

  paramsOf(proc) {
    const seen = new Set();
    return this.symbols.filter((s) => s.kind === 'param' && s.container === proc.name && !seen.has(s.name) && seen.add(s.name));
  }

  declaration(s) {
    const name = this.displayName(s);
    if (s.kind === 'process' || s.kind === 'function') {
      // A process returns its id; only a function's return type says something.
      const params = this.paramsOf(s).map((p) => p.type + ' ' + this.displayName(p)).join(', ');
      return (s.kind === 'function' ? 'function ' + s.type + ' ' : 'process ') + name + '(' + params + ')';
    }
    if (s.kind === 'sysproc') {
      const paren = s.signature.indexOf('(');
      const d = docOf(s);
      const params = d ? '(' + (d.params || []).map((p) => p.type + ' ' + p.name).join(', ') + ')' : paren < 0 ? '()' : s.signature.slice(paren);
      return (s.type === 'undefined' ? '' : s.type + ' ') + name + params;
    }
    if (s.kind === 'const') return 'const ' + name + ' = ' + (s.type === 'string' ? '"' + s.value + '"' : s.value);
    if (s.kind === 'define') return '#define ' + name + ' ' + s.value;
    if (s.kind === 'type') return 'type ' + name;
    return s.kind + ' ' + s.type + ' ' + name;
  }

  // Markdown for a hover.
  describe(s) {
    let code = [this.declaration(s)];
    let about = '';
    if (s.kind === 'sysproc') {
      const overloads = [s, ...this.symbols.filter((o) => o !== s && o.kind === 'sysproc' && o.name === s.name)];
      for (const o of overloads.slice(1)) code.push(this.declaration(o));
      // The documentation of every overload, each text and parameter once.
      const docs = [];
      const results = [];
      const params = [];
      for (const d of overloads.map(docOf).filter(Boolean)) {
        if (d.doc && !docs.includes(d.doc)) docs.push(d.doc);
        if (d.returns && !results.includes(d.returns)) results.push(d.returns);
        for (const p of d.params || []) if (!params.some(([name]) => name === p.name)) params.push([p.name, p.doc]);
      }
      about = docMarkdown(docs.join('\n\n'), params, results.join('; '));
    }
    if (s.kind === 'type') {
      const members = this.symbols.filter((m) => m.kind === 'member' && m.container === s.name);
      if (members.length) {
        code = ['type ' + this.displayName(s), ...members.map((m) => '    ' + m.type + ' ' + this.displayName(m) + ';'), 'end'];
      }
    }
    let where = '';
    if (s.container) where = (s.kind === 'member' ? 'Member of ' : 'In ') + s.container.toLowerCase();
    if (s.module) where = 'From ' + s.module;
    const text = '```bennu\n' + code.join('\n') + '\n```' + (about ? '\n\n' + about : '');
    return where ? text + '\n\n' + where : text;
  }

  // ---- requests; text is the cursor's line, column a 0-based index in it

  hover(path, line, text, column) {
    const w = wordAt(text, column);
    if (!w.word) return null;
    const found = this.lookup(w.word, path, line, afterDot(text, w.start));
    return found.length ? { markdown: this.describe(found[0]), start: w.start, end: w.end } : null;
  }

  definition(path, line, text, column) {
    const w = wordAt(text, column);
    if (!w.word) return null;
    const s = this.lookup(w.word, path, line, afterDot(text, w.start)).find((x) => x.path);
    return s ? { path: s.path, ...this.site(s) } : null;
  }

  // The export of a module not imported yet that is named name, or null.
  availableFor(name) {
    const wanted = String(name || '').toUpperCase();
    return this.available.find((s) => s.name === wanted) || null;
  }

  // Items of { label, kind, detail, documentation?, module? }; kind is a symbol kind or
  // 'keyword'; documentation is Markdown. An item with module comes from a module the
  // program does not import yet.
  completion(path, line, text, column) {
    const items = [];
    const seen = new Set();
    const add = (s) => {
      // Compiler internals such as #COPY# cannot be written in a program.
      if (!isWordStart(s.name[0]) || seen.has(s.name)) return;
      seen.add(s.name);
      const d = docOf(s);
      items.push({ label: this.displayName(s), kind: s.kind, detail: s.kind === 'type' ? 'type' : this.declaration(s), documentation: d ? overloadMarkdown(d) : undefined });
    };

    const start = wordAt(text, column).start;
    let dot = start;
    while (dot > 0 && /[ \t]/.test(text[dot - 1])) dot--;
    if (dot > 0 && text[dot - 1] === '.') {
      // After "name.", the members of name's type.
      let baseEnd = dot - 1;
      while (baseEnd > 0 && (text[baseEnd - 1] === ' ' || text[baseEnd - 1] === ']')) {
        baseEnd = text[baseEnd - 1] === ']' ? text.lastIndexOf('[', baseEnd - 1) : baseEnd - 1;
        if (baseEnd < 0) return items;
      }
      const base = wordAt(text, baseEnd);
      const owner = this.lookup(base.word, path, line, afterDot(text, base.start))[0];
      if (owner) {
        const type = owner.type.toUpperCase().split(/[[ ]/)[0];
        for (const m of this.symbols) if (m.kind === 'member' && (m.container === type || m.container === owner.name)) add(m);
      }
      return items;
    }

    const scope = this.scopeAt(path, line);
    for (const s of this.symbols) if (scoped(s) && s.container === scope) add(s);
    for (const s of this.symbols) if (!scoped(s) && s.kind !== 'member' && s.kind !== 'scope') add(s);
    for (const k of KEYWORDS) {
      if (seen.has(k.toUpperCase())) continue;
      seen.add(k.toUpperCase());
      items.push({ label: k, kind: 'keyword', detail: '' });
    }
    for (const s of this.available) {
      if (seen.has(s.name)) continue;
      seen.add(s.name);
      const d = docOf(s);
      items.push({ label: s.name.toLowerCase(), kind: s.kind, detail: this.declaration(s) + ' (import ' + s.module + ')', documentation: d ? overloadMarkdown(d) : undefined, module: s.module });
    }
    return items;
  }

  // { signatures: [{ label, documentation?, parameters: [{ label, documentation? }] }],
  //   activeSignature, activeParameter } or null; a signature's documentation is Markdown.
  signature(path, line, text, column) {
    let depth = 0;
    let active = 0;
    let quoted = false;
    let open = -1;
    for (let i = column; i-- > 0;) {
      const ch = text[i];
      if (ch === '"') {
        quoted = !quoted;
        continue;
      }
      if (quoted) continue;
      if (ch === ')') depth++;
      else if (ch === '(') {
        if (!depth) {
          open = i;
          break;
        }
        depth--;
      } else if (ch === ',' && !depth) active++;
    }
    if (open < 0) return null;
    let end = open;
    while (end > 0 && /[ \t]/.test(text[end - 1])) end--;
    if (!end || !isWordChar(text[end - 1])) return null;
    const name = wordAt(text, end - 1).word;
    const signatures = [];
    for (const s of this.lookup(name, path, line)) {
      if (s.kind !== 'process' && s.kind !== 'function' && s.kind !== 'sysproc') continue;
      let parameters;
      let documentation;
      const d = docOf(s);
      if (d) {
        parameters = (d.params || []).map((p) => ({ label: p.type + ' ' + p.name, documentation: p.doc || undefined }));
        documentation = docMarkdown(d.doc, [], d.returns) || undefined;
      } else if (s.kind === 'sysproc') {
        const inner = signatureTypes(s);
        parameters = inner ? inner.split(', ').map((label) => ({ label })) : [];
      } else {
        if (!s.defined && signatures.length) continue;
        parameters = this.paramsOf(s).map((p) => ({ label: p.type + ' ' + this.displayName(p) }));
      }
      signatures.push({ label: this.declaration(s), documentation, parameters });
      if (s.kind !== 'sysproc') break;
    }
    if (!signatures.length) return null;
    // Of the overloads, the first that takes this many arguments.
    const chosen = Math.max(0, signatures.findIndex((s) => s.parameters.length > active));
    return { signatures, activeSignature: chosen, activeParameter: active };
  }

  // Outline of path: [{ name, kind, detail, line, endLine, start, end, children }].
  outline(path) {
    const ends = new Map();
    for (const s of this.symbols) if (s.kind === 'scope' && s.path === path) ends.set(s.name, s.end);
    const entry = (s, kind, detail) => {
      const site = this.site(s);
      const endLine = (s.kind === 'process' || s.kind === 'function') && ends.has(s.name) ? ends.get(s.name) : s.line;
      return { name: site.name, kind, detail, line: s.line, endLine, start: site.start, end: site.end, children: [] };
    };
    const result = [];
    const done = new Set();
    for (const s of this.symbols) {
      if (s.path !== path) continue;
      if (s.kind === 'process' || s.kind === 'function') {
        // Prefer the definition over a DECLARE.
        const later = !s.defined && this.symbols.some((o) => o.name === s.name && o.kind === s.kind && o.defined && o.path === path);
        if (later || done.has(s.kind + s.name)) continue;
        done.add(s.kind + s.name);
        const item = entry(s, s.kind, this.declaration(s));
        for (const v of this.symbols) {
          if (scoped(v) && v.container === s.name && v.path === path) item.children.push(entry(v, 'variable', v.kind + ' ' + v.type));
        }
        result.push(item);
      } else if (s.kind === 'type') {
        const item = entry(s, 'type', 'type');
        for (const m of this.symbols) if (m.kind === 'member' && m.container === s.name && m.path === path) item.children.push(entry(m, 'member', m.type));
        result.push(item);
      } else if (s.kind === 'const' || s.kind === 'define') {
        result.push(entry(s, 'const', this.declaration(s)));
      } else if (s.kind === 'global' || s.kind === 'local' || ((s.kind === 'private' || s.kind === 'public') && s.container === 'MAIN')) {
        result.push(entry(s, 'variable', s.kind + ' ' + s.type));
      }
    }
    return result;
  }

  // Diagnostics of path: [{ error, message, line, start, end }].
  problems(path) {
    return this.diagnostics.filter((d) => d.path === path).map((d) => {
      const text = this.lineText(path, d.line);
      let token = d.token;
      if (token.length >= 2 && token[0] === '"' && token[token.length - 1] === '"') token = token.slice(1, -1);
      const at = !token ? -1 : isWordChar(token[0]) ? findWord(text, token) : text.toUpperCase().indexOf(token.toUpperCase());
      if (at >= 0) return { error: d.error, message: d.message, line: Math.max(1, d.line), start: at, end: at + token.length };
      const first = text.search(/[^ \t]/);
      return { error: d.error, message: d.message, line: Math.max(1, d.line), start: first < 0 ? 0 : first, end: text.length };
    });
  }
}

// True when the word starting at start follows a dot.
function afterDot(text, start) {
  let i = start;
  while (i > 0 && /[ \t]/.test(text[i - 1])) i--;
  return i > 0 && text[i - 1] === '.';
}

// Where import "module" goes in a source: after its last import, else after a
// PROGRAM line, else at the top; with or without ";" as the file does.
// Returns { line, column, text }: insert text at that 1-based line and 0-based column.
export function importEdit(source, module) {
  const lines = String(source).split(/\r?\n/);
  let anchor = -1;
  let semicolon = true;
  let imports = false;
  lines.forEach((raw, i) => {
    const rest = raw.trimStart().toLowerCase();
    if (/^import[ "]/.test(rest)) {
      anchor = i;
      semicolon = rest.includes(';');
      imports = true;
    } else if (!imports && /^program /.test(rest)) anchor = i;
  });
  const line = 'import "' + module + '"' + (semicolon ? ';' : '');
  if (anchor < 0) return { line: 1, column: 0, text: line + '\n' };
  return { line: anchor + 1, column: lines[anchor].length, text: '\n' + line };
}
