/* Monaco language and language features for BennuGD.
 * Completion, hover, definition, signatures, outline and problems come from the
 * bgdc.wasm --symbols report, as in tools/bgdc-lsp; nothing here lists the API. */

import { analyzeWithBgdc } from './bgdc.js';
import { Analysis, importEdit, setFunctionDocs } from './bennu-symbols.js';

// Parameter names and descriptions of module functions, installed next to this
// file by the wasm package (cmake/FunctionDocs.cmake). Without it, signatures show types only.
fetch(new URL('./functions.json', import.meta.url))
  .then((res) => (res.ok ? res.json() : null))
  .then((json) => json && setFunctionDocs(json))
  .catch(() => {});

// Words coloured as keywords.
const HIGHLIGHT = [
  'program', 'process', 'function', 'begin', 'end', 'frame', 'loop',
  'from', 'to', 'step', 'while', 'repeat', 'until', 'for', 'if', 'else',
  'elseif', 'elif', 'elsif', 'switch', 'case', 'default', 'break', 'continue',
  'return', 'global', 'local', 'public', 'private', 'const', 'type', 'struct',
  'pointer', 'import', 'include', 'onexit', 'onerror', 'clone', 'signal',
  'declare', 'debug', 'yield', 'sizeof', 'offset', 'int', 'float', 'string',
  'byte', 'word', 'dword', 'short', 'char', 'signed', 'unsigned',
  'and', 'or', 'xor', 'not', 'mod'
];

const SOURCE_RE = /\.(prg|inc|h)$/i;
const DELAY = 300; // ms of quiet typing before an analysis

// The language: call before creating an editor that uses it.
export function registerBennu(monaco) {
  monaco.languages.register({ id: 'bennu' });
  monaco.languages.setLanguageConfiguration('bennu', {
    comments: { lineComment: '//', blockComment: ['/*', '*/'] },
    brackets: [['(', ')'], ['[', ']']],
    autoClosingPairs: [
      { open: '(', close: ')' },
      { open: '[', close: ']' },
      { open: '"', close: '"' },
      { open: "'", close: "'" }
    ],
    surroundingPairs: [
      { open: '(', close: ')' },
      { open: '[', close: ']' },
      { open: '"', close: '"' },
      { open: "'", close: "'" }
    ],
    wordPattern: /(-?\d*\.\d\w*)|([^\`\~\!\@\#\%\^\&\*\(\)\-\=\+\[\{\]\}\\\|\;\:\'\"\,\.\<\>\/\?\s]+)/g
  });
  monaco.languages.setMonarchTokensProvider('bennu', {
    ignoreCase: true,
    keywords: HIGHLIGHT,
    tokenizer: {
      root: [
        [/\/\/.*$/, 'comment'],
        [/\/\*/, 'comment', '@comment'],
        [/"([^"\\]|\\.)*"/, 'string'],
        [/'([^'\\]|\\.)*'/, 'string'],
        [/\b\d+\b/, 'number'],
        [/#\w+/, 'keyword'],
        [/[a-zA-Z_][\w]*/, {
          cases: {
            '@keywords': 'keyword',
            '@default': 'identifier'
          }
        }]
      ],
      comment: [
        [/[^/*]+/, 'comment'],
        [/\*\//, 'comment', '@pop'],
        [/[/*]/, 'comment']
      ]
    }
  });

}

/* Language features for editor. hooks:
 *   currentPath()          project path of the file in the editor
 *   files()                project files (path → bytes), with the editor's unsaved text
 *   listPaths()            project paths
 *   open(path)             shows a project file in the editor
 *   log(text, error)       IDE console
 * Returns { changed(), opened() } for the IDE to call on edits and file switches. */
export function attachBennuFeatures(monaco, editor, hooks) {
  const K = monaco.languages.CompletionItemKind;
  const InsertSnippet = monaco.languages.CompletionItemInsertTextRule.InsertAsSnippet;

  const snippets = [
    { label: 'process', insert: 'PROCESS ${1:Name}()\nBEGIN\n    $0\n    FRAME;\nEND', doc: 'Process definition' },
    { label: 'function', insert: 'FUNCTION ${1:Name}()\nBEGIN\n    $0\nEND', doc: 'Function definition' },
    { label: 'loop', insert: 'LOOP\n    $0\n    FRAME;\nEND', doc: 'Main loop' },
    { label: 'if', insert: 'IF (${1:cond})\n    $0\nEND', doc: 'If block' },
    { label: 'else', insert: 'ELSE\n    $0', doc: 'Else branch' },
    { label: 'elseif', insert: 'ELSEIF (${1:cond})\n    $0', doc: 'Elseif branch' },
    { label: 'while', insert: 'WHILE (${1:cond})\n    $0\nEND', doc: 'While loop' },
    { label: 'repeat', insert: 'REPEAT\n    $0\nUNTIL (${1:cond});', doc: 'Repeat/until loop' },
    { label: 'from', insert: 'FROM ${1:i} = ${2:0} TO ${3:10}\n    $0\nEND', doc: 'Counted loop' },
    { label: 'switch', insert: 'SWITCH (${1:value})\n    CASE ${2:0}:\n        $0\n    DEFAULT:\nEND', doc: 'Switch block' },
    { label: 'import', insert: 'import "${1:mod_video}"', doc: 'Import a module' },
    { label: 'include', insert: 'include "${1:file.inc}"', doc: 'Include a source file' },
    { label: 'private', insert: 'PRIVATE\n    ${1:int n};\n', doc: 'Private variables' },
    { label: 'global', insert: 'GLOBAL\n    ${1:int n};\n', doc: 'Global variables' }
  ];

  const service = new Service(monaco, editor, hooks);
  const SCHEME = 'bennu-project';
  const uriFor = (path) => monaco.Uri.from({ scheme: SCHEME, path: '/' + path });

  // The project path and the analysis for a model: the editor's, or a definition target's.
  const at = async (model, position) => {
    const path = model === editor.getModel() ? hooks.currentPath() : model.uri.scheme === SCHEME ? model.uri.path.slice(1) : '';
    if (!path || !SOURCE_RE.test(path)) return null;
    const analysis = await service.analysisFor(path);
    if (!analysis) return null;
    const text = model.getLineContent(position.lineNumber);
    return { path, analysis, line: position.lineNumber, text, column: position.column - 1 };
  };

  const completionKind = {
    process: K.Function, function: K.Function, sysproc: K.Function,
    const: K.Constant, define: K.Constant, type: K.Struct, member: K.Field, keyword: K.Keyword
  };

  monaco.languages.registerCompletionItemProvider('bennu', {
    triggerCharacters: ['.', '"'],
    async provideCompletionItems(model, position) {
      const word = model.getWordUntilPosition(position);
      const range = {
        startLineNumber: position.lineNumber,
        startColumn: word.startColumn,
        endLineNumber: position.lineNumber,
        endColumn: word.endColumn
      };
      const until = model.getLineContent(position.lineNumber).slice(0, position.column - 1);

      // import "…" and include "…": the modules in bgdc.wasm, the project's sources.
      const quoted = until.match(/^\s*(?:#\s*)?(import|include)\s+"([^"]*)$/i);
      if (quoted) {
        const typed = quoted[2];
        const quoteRange = { ...range, startColumn: position.column - typed.length };
        const include = quoted[1].toLowerCase() === 'include';
        const names = include
          ? hooks.listPaths().filter((p) => SOURCE_RE.test(p) && p !== hooks.currentPath())
          : (await service.modules()).filter((m) => m.startsWith('mod_'));
        return {
          suggestions: names.map((name) => ({
            label: name,
            kind: include ? K.File : K.Module,
            insertText: name,
            range: quoteRange,
            detail: include ? 'project file' : 'module'
          }))
        };
      }

      const here = await at(model, position);
      const items = here ? here.analysis.completion(here.path, here.line, here.text, here.column) : [];
      const afterDot = /\.\s*\w*$/.test(until);
      const imports = new Map(); // module → the edit that imports it
      const importFor = (module) => {
        if (!imports.has(module)) imports.set(module, [toTextEdit(monaco, importEdit(model.getValue(), module))]);
        return imports.get(module);
      };
      const suggestions = items.map((item) => ({
        label: item.module ? { label: item.label, description: 'import ' + item.module } : item.label,
        kind: completionKind[item.kind] ?? K.Variable,
        insertText: item.label,
        detail: item.detail || undefined,
        documentation: item.documentation ? { value: item.documentation } : undefined,
        range,
        // The scope's own names, then the program's and the modules', snippets,
        // keywords, and last the exports of modules to import.
        sortText: (item.module ? '4' : { param: '0', private: '0', public: '0', keyword: '3' }[item.kind] ?? '1') + item.label.toLowerCase(),
        additionalTextEdits: item.module ? importFor(item.module) : undefined
      }));
      if (!afterDot) {
        for (const sn of snippets) {
          suggestions.push({
            label: sn.label,
            kind: K.Snippet,
            insertText: sn.insert,
            insertTextRules: InsertSnippet,
            documentation: sn.doc,
            detail: 'snippet',
            range,
            sortText: '2' + sn.label
          });
        }
      }
      return { suggestions };
    }
  });

  // Quick fix: import the module that declares a name bgdc did not know.
  monaco.languages.registerCodeActionProvider('bennu', {
    async provideCodeActions(model, range, context) {
      const actions = [];
      const offered = new Set();
      for (const marker of context.markers) {
        if (marker.source !== 'bgdc') continue;
        const here = await at(model, { lineNumber: marker.startLineNumber, column: marker.startColumn });
        if (!here) continue;
        const word = model.getWordAtPosition({ lineNumber: marker.startLineNumber, column: marker.startColumn });
        const found = word && here.analysis.availableFor(word.word);
        if (!found || offered.has(found.module)) continue;
        offered.add(found.module);
        actions.push({
          title: 'Import ' + found.module,
          kind: 'quickfix',
          isPreferred: true,
          diagnostics: [marker],
          edit: {
            edits: [{
              resource: model.uri,
              versionId: model.getVersionId(),
              textEdit: toTextEdit(monaco, importEdit(model.getValue(), found.module))
            }]
          }
        });
      }
      return { actions, dispose() {} };
    }
  });

  monaco.languages.registerHoverProvider('bennu', {
    async provideHover(model, position) {
      const here = await at(model, position);
      const hover = here && here.analysis.hover(here.path, here.line, here.text, here.column);
      if (!hover) return null;
      return {
        range: new monaco.Range(position.lineNumber, hover.start + 1, position.lineNumber, hover.end + 1),
        contents: [{ value: hover.markdown }]
      };
    }
  });

  monaco.languages.registerDefinitionProvider('bennu', {
    async provideDefinition(model, position) {
      const here = await at(model, position);
      const target = here && here.analysis.definition(here.path, here.line, here.text, here.column);
      if (!target) return null;
      const range = new monaco.Range(target.line, target.start + 1, target.line, target.end + 1);
      if (target.path === here.path) return { uri: model.uri, range };
      // Another file: a model of it for peeking; opening it goes through the opener below.
      const uri = uriFor(target.path);
      const text = new TextDecoder().decode(hooks.files()[target.path] || new Uint8Array());
      const side = monaco.editor.getModel(uri) || monaco.editor.createModel(text, 'bennu', uri);
      if (side.getValue() !== text) side.setValue(text);
      return { uri, range };
    }
  });

  monaco.editor.registerEditorOpener({
    openCodeEditor(source, resource, selection) {
      if (resource.scheme !== SCHEME) return false;
      hooks.open(resource.path.slice(1));
      if (selection && 'startLineNumber' in selection) {
        editor.setSelection(selection);
        editor.revealRangeInCenter(selection);
      } else if (selection) {
        editor.setPosition(selection);
        editor.revealPositionInCenter(selection);
      }
      editor.focus();
      return true;
    }
  });

  monaco.languages.registerSignatureHelpProvider('bennu', {
    signatureHelpTriggerCharacters: ['(', ','],
    async provideSignatureHelp(model, position) {
      const here = await at(model, position);
      const help = here && here.analysis.signature(here.path, here.line, here.text, here.column);
      if (!help) return null;
      return {
        dispose() {},
        value: {
          signatures: help.signatures.map((s) => ({
            label: s.label,
            documentation: s.documentation ? { value: s.documentation } : undefined,
            parameters: s.parameters.map((p) => ({ label: p.label, documentation: p.documentation }))
          })),
          activeSignature: help.activeSignature,
          activeParameter: help.activeParameter
        }
      };
    }
  });

  const symbolKind = {
    process: monaco.languages.SymbolKind.Function,
    function: monaco.languages.SymbolKind.Function,
    type: monaco.languages.SymbolKind.Struct,
    member: monaco.languages.SymbolKind.Field,
    const: monaco.languages.SymbolKind.Constant,
    variable: monaco.languages.SymbolKind.Variable
  };

  monaco.languages.registerDocumentSymbolProvider('bennu', {
    async provideDocumentSymbols(model) {
      const here = await at(model, { lineNumber: 1, column: 1 });
      if (!here) return [];
      const lines = model.getLineCount();
      const convert = (item) => {
        const line = Math.min(Math.max(1, item.line), lines);
        const endLine = Math.min(Math.max(line, item.endLine), lines);
        return {
          name: item.name,
          detail: item.detail,
          kind: symbolKind[item.kind] ?? monaco.languages.SymbolKind.Variable,
          tags: [],
          range: new monaco.Range(line, 1, endLine, model.getLineMaxColumn(endLine)),
          selectionRange: new monaco.Range(line, item.start + 1, line, item.end + 1),
          children: item.children.map(convert)
        };
      };
      return here.analysis.outline(here.path).map(convert);
    }
  });

  return { changed: () => service.changed(), opened: () => service.opened() };
}

function toTextEdit(monaco, edit) {
  return { range: new monaco.Range(edit.line, edit.column + 1, edit.line, edit.column + 1), text: edit.text };
}

// Runs bgdc.wasm --symbols on the root program of the file in the editor, after
// edits settle, and keeps the latest analysis of each root program.
class Service {
  constructor(monaco, editor, hooks) {
    this.monaco = monaco;
    this.editor = editor;
    this.hooks = hooks;
    this.analyses = new Map(); // root path → Analysis
    this.owner = new Map();    // included path → root path
    this.dirty = new Set();    // roots whose analysis is out of date
    this.timer = null;
    this.running = Promise.resolve();
    this.failed = '';
  }

  // The program compiled for path: itself, the program that includes it, or the first program.
  rootFor(path) {
    if (/\.prg$/i.test(path)) return path;
    const owner = this.owner.get(path);
    if (owner && this.hooks.listPaths().includes(owner)) return owner;
    return this.hooks.listPaths().find((p) => /\.prg$/i.test(p)) || path;
  }

  changed() {
    for (const root of this.analyses.keys()) this.dirty.add(root);
    const path = this.hooks.currentPath();
    if (!SOURCE_RE.test(path)) return;
    this.dirty.add(this.rootFor(path));
    clearTimeout(this.timer);
    this.timer = setTimeout(() => this.flush(this.rootFor(path)), DELAY);
  }

  opened() {
    const path = this.hooks.currentPath();
    const model = this.editor.getModel();
    if (model) this.monaco.editor.setModelMarkers(model, 'bgdc', []);
    if (!SOURCE_RE.test(path)) return;
    const root = this.rootFor(path);
    if (!this.analyses.has(root) || this.dirty.has(root)) {
      this.dirty.add(root);
      this.flush(root);
    } else this.mark(this.analyses.get(root));
  }

  // Analyses root now if it is out of date; resolves when queued analyses are done.
  flush(root) {
    const roots = [root];
    // An edit still waiting: its program too, so that the editor's problems catch up.
    if (this.timer && SOURCE_RE.test(this.hooks.currentPath())) roots.push(this.rootFor(this.hooks.currentPath()));
    clearTimeout(this.timer);
    this.timer = null;
    for (const r of new Set(roots)) {
      if (this.dirty.has(r) || !this.analyses.has(r)) {
        this.dirty.add(r);
        this.running = this.running.then(() => this.analyze(r));
      }
    }
    return this.running;
  }

  async analyze(root) {
    if (!this.dirty.has(root) && this.analyses.has(root)) return;
    this.dirty.delete(root);
    const all = this.hooks.files();
    const files = {};
    for (const [path, data] of Object.entries(all)) if (SOURCE_RE.test(path)) files[path] = data;
    try {
      const report = await analyzeWithBgdc(files, root);
      const decoder = new TextDecoder();
      const analysis = new Analysis(report, root, (path) => (files[path] ? decoder.decode(files[path]) : ''));
      this.analyses.set(root, analysis);
      for (const path of analysis.files) if (path !== root && !/\.prg$/i.test(path)) this.owner.set(path, root);
      this.failed = '';
      this.mark(analysis);
    } catch (err) {
      // Keep the last analysis; say why once until an analysis works again.
      if (this.failed !== err.message) this.hooks.log('Language features: ' + err.message, true);
      this.failed = err.message;
    }
  }

  // The latest analysis that covers path, after any edits made so far.
  async analysisFor(path) {
    const root = this.rootFor(path);
    await this.flush(root);
    return this.analyses.get(root) || null;
  }

  async modules() {
    const path = this.hooks.currentPath();
    const analysis = SOURCE_RE.test(path) ? await this.analysisFor(path) : [...this.analyses.values()][0];
    return analysis ? analysis.modules : [];
  }

  // Problems of the file in the editor, as markers.
  mark(analysis) {
    const model = this.editor.getModel();
    const path = this.hooks.currentPath();
    if (!model || this.rootFor(path) !== analysis.root) return;
    const S = this.monaco.MarkerSeverity;
    const lines = model.getLineCount();
    const markers = analysis.problems(path).map((p) => {
      const line = Math.min(p.line, lines);
      return {
        severity: p.error ? S.Error : S.Warning,
        message: p.message,
        source: 'bgdc',
        startLineNumber: line,
        startColumn: p.start + 1,
        endLineNumber: line,
        endColumn: Math.max(p.end, p.start + 1) + 1
      };
    });
    this.monaco.editor.setModelMarkers(model, 'bgdc', markers);
  }
}
