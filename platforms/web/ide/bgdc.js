/* Run WASI bgdc.wasm against a snapshot of the virtual FS. */

import {
  WASI,
  WASIProcExit,
  File,
  OpenFile,
  ConsoleStdout,
  PreopenDirectory,
  Directory
} from 'https://cdn.jsdelivr.net/npm/@bjorn3/browser_wasi_shim@0.4.2/+esm';

let compiled;

function wasmUrl() {
  return new URL('../bgdc.wasm', window.location.href).href;
}

export async function loadBgdc() {
  if (compiled) return compiled;
  const url = wasmUrl();
  const res = await fetch(url);
  if (!res.ok) {
    throw new Error(
      `bgdc.wasm not found (${res.status}). Build the WASI compiler and place bgdc.wasm next to the web player.`
    );
  }
  const buf = await res.arrayBuffer();
  compiled = await WebAssembly.compile(buf);
  return compiled;
}

function inodeFromFlat(files) {
  const root = new Map();

  const dirMap = (node) => {
    if (node instanceof Directory) return node.contents;
    return node;
  };

  for (const [path, data] of Object.entries(files)) {
    const parts = path.split('/').filter(Boolean);
    if (!parts.length) continue;
    let cursor = root;
    for (let i = 0; i < parts.length - 1; i++) {
      const name = parts[i];
      let child = cursor.get(name);
      if (!(child instanceof Directory)) {
        child = new Directory([]);
        cursor.set(name, child);
      }
      cursor = dirMap(child);
    }
    cursor.set(parts[parts.length - 1], new File(new Uint8Array(data)));
  }

  return [...root.entries()];
}

function flattenInodes(contents, prefix, out) {
  if (!contents) return;
  const entries = contents instanceof Map ? contents : new Map(contents);
  for (const [name, node] of entries) {
    const path = prefix ? `${prefix}/${name}` : name;
    if (node instanceof Directory || (node && node.contents)) {
      flattenInodes(node.contents, path, out);
    } else if (node && node.data) {
      out[path] = new Uint8Array(node.data);
    }
  }
}

const DEBUG_LINE = /^\s*debug\s*;\s*(?:\/\/.*)?$/i;
const DEBUG_IMPORT = /^\s*import\s+["']mod_debug["']\s*;?\s*(?:\/\/.*)?$/i;
const INCLUDE_LINE = /^\s*include\s+["']([^"']+)["']/i;

function sourceText(data) {
  if (typeof data === 'string') return data;
  return new TextDecoder().decode(data);
}

export function sourceHasDebug(files, entry) {
  const pending = [String(entry || '').replace(/\\/g, '/').replace(/^\/+/, '')];
  const seen = new Set();
  while (pending.length) {
    const path = pending.pop();
    if (!path || seen.has(path)) continue;
    seen.add(path);
    const raw = files[path];
    if (!raw) continue;
    const lines = sourceText(raw).split(/\r?\n/);
    if (lines.some((line) => DEBUG_LINE.test(line) || DEBUG_IMPORT.test(line))) return true;
    const dir = path.includes('/') ? path.slice(0, path.lastIndexOf('/') + 1) : '';
    for (const line of lines) {
      const included = line.match(INCLUDE_LINE);
      if (!included) continue;
      const name = included[1].replace(/\\/g, '/').replace(/^\/+/, '');
      pending.push(name);
      if (dir && !name.startsWith(dir)) pending.push(dir + name);
    }
  }
  return false;
}

export async function compileWithBgdc(files, sourcePath, onLine, debug = false) {
  const wasm = await loadBgdc();
  const logs = [];
  const say = (line) => {
    logs.push(line);
    if (onLine) onLine(line);
  };

  const root = new PreopenDirectory('.', inodeFromFlat(files));
  const args = debug
    ? ['bgdc', '-g', '-o', dcbNameFor(sourcePath), sourcePath]
    : ['bgdc', '-o', dcbNameFor(sourcePath), sourcePath];
  const env = ['LANG=en', 'LC_ALL=C'];
  const fds = [
    new OpenFile(new File([])),
    ConsoleStdout.lineBuffered((msg) => say(msg)),
    ConsoleStdout.lineBuffered((msg) => say(msg)),
    root
  ];

  const wasi = new WASI(args, env, fds);
  const instance = await WebAssembly.instantiate(wasm, {
    wasi_snapshot_preview1: wasi.wasiImport
  });

  let exitCode = 0;
  try {
    const ret = wasi.start(instance);
    if (typeof ret === 'number') exitCode = ret;
  } catch (err) {
    if (err instanceof WASIProcExit) exitCode = err.code;
    else throw err;
  }

  const written = {};
  flattenInodes(root.dir ? root.dir.contents : root.contents, '', written);
  return { exitCode, logs, files: written };
}

export function dcbNameFor(sourcePath) {
  const norm = sourcePath.replace(/\\/g, '/');
  const slash = norm.lastIndexOf('/');
  const dir = slash >= 0 ? norm.slice(0, slash + 1) : '';
  const base = (slash >= 0 ? norm.slice(slash + 1) : norm) || 'out.prg';
  return dir + base.replace(/\.[^.]+$/, '') + '.dcb';
}
