/* Export dialog: platform notes first, ZIP download after confirm. */

import { zipStore } from './zip.js';
import {
  PLATFORMS,
  platformById,
  collectGameFiles,
  buildPackage,
  zipFileName
} from './export-platforms.js';

let dialog;
let listEl;
let bodyEl;
let filesEl;
let errorEl;
let downloadBtn;
let state = { platformId: 'web', sourcePath: '' };
let key2joyPromise;

function key2joyBytes() {
  if (!key2joyPromise) {
    key2joyPromise = fetch(new URL('./key2joy.cfg', import.meta.url))
      .then((res) => (res.ok ? res.arrayBuffer() : null))
      .then((buf) => (buf ? new Uint8Array(buf) : null))
      .catch(() => null);
  }
  return key2joyPromise;
}

function programName(path) {
  const norm = String(path || '').replace(/\\/g, '/');
  const slash = norm.lastIndexOf('/');
  return (slash >= 0 ? norm.slice(slash + 1) : norm) || 'game.prg';
}

function previewFiles(platform) {
  const names = ['main.dcb'];
  if (!state.vfs) return names;
  const dir = state.vfs.parent(state.sourcePath || '');
  const prefix = dir ? dir + '/' : '';
  for (const path of state.vfs.list()) {
    if (prefix && !path.startsWith(prefix)) continue;
    const rel = prefix ? path.slice(prefix.length) : path;
    if (!rel || /\.(prg|dcb)$/i.test(rel.split('/').pop())) continue;
    names.push(rel);
  }
  names.sort((a, b) => a.localeCompare(b));
  if (platform.key2joy && !names.includes('key2joy.cfg')) names.push('key2joy.cfg');
  const roots = platform.roots && platform.roots.length ? platform.roots : [''];
  const out = [];
  for (const root of roots) {
    for (const rel of names) out.push(root ? `${root}/${rel}` : rel);
  }
  out.push('INSTALL.md');
  return out;
}

function fillText(parent, text) {
  parent.textContent = text;
}

function render() {
  const platform = platformById(state.platformId) || PLATFORMS[0];
  state.platformId = platform.id;
  listEl.querySelectorAll('[data-platform]').forEach((btn) => {
    const on = btn.dataset.platform === platform.id;
    btn.classList.toggle('active', on);
    btn.setAttribute('aria-selected', on ? 'true' : 'false');
  });

  bodyEl.replaceChildren();
  const title = document.createElement('h3');
  title.textContent = platform.name;
  const about = document.createElement('p');
  fillText(about, platform.about);
  const runtimeH = document.createElement('h4');
  runtimeH.textContent = 'Interpreter';
  const runtime = document.createElement('p');
  fillText(runtime, platform.runtime);
  const stepsH = document.createElement('h4');
  stepsH.textContent = 'Install';
  const steps = document.createElement('ol');
  for (const step of platform.steps) {
    const li = document.createElement('li');
    fillText(li, step);
    steps.appendChild(li);
  }
  const containsH = document.createElement('h4');
  containsH.textContent = 'This ZIP';
  const contains = document.createElement('p');
  fillText(contains, platform.contains);
  bodyEl.append(title, about, runtimeH, runtime, stepsH, steps, containsH, contains);

  const paths = previewFiles(platform);
  const shown = paths.slice(0, 14);
  filesEl.replaceChildren();
  for (const path of shown) {
    const li = document.createElement('li');
    li.textContent = path;
    filesEl.appendChild(li);
  }
  if (paths.length > shown.length) {
    const li = document.createElement('li');
    li.textContent = `and ${paths.length - shown.length} more`;
    filesEl.appendChild(li);
  }

  const src = state.sourcePath;
  const ready = !!(src && /\.prg$/i.test(src));
  downloadBtn.disabled = !ready || state.busy;
  if (state.message) {
    errorEl.hidden = false;
    errorEl.textContent = state.message;
  } else if (!ready) {
    errorEl.hidden = false;
    errorEl.textContent = 'Open a .prg file. Export compiles it, then downloads the ZIP.';
  } else {
    errorEl.hidden = true;
  }
}

function ensure() {
  if (dialog) return;
  dialog = document.createElement('dialog');
  dialog.id = 'export-dialog';
  dialog.setAttribute('aria-labelledby', 'export-title');

  const head = document.createElement('div');
  head.className = 'export-head';
  const h2 = document.createElement('h2');
  h2.id = 'export-title';
  h2.textContent = 'Export';
  const intro = document.createElement('p');
  intro.textContent = 'Compiles the open program and downloads main.dcb plus assets in that platform’s install layout. Read the notes, then download. The interpreter binary stays in the matching BennuGD64 release.';
  head.append(h2, intro);

  const grid = document.createElement('div');
  grid.className = 'export-grid';
  listEl = document.createElement('div');
  listEl.className = 'export-list';
  listEl.setAttribute('role', 'listbox');
  listEl.setAttribute('aria-label', 'Platform');
  let group = '';
  for (const platform of PLATFORMS) {
    if (platform.group !== group) {
      group = platform.group;
      const label = document.createElement('div');
      label.className = 'export-group';
      label.textContent = group;
      listEl.appendChild(label);
    }
    const btn = document.createElement('button');
    btn.type = 'button';
    btn.className = 'export-platform';
    btn.dataset.platform = platform.id;
    btn.textContent = platform.name;
    btn.setAttribute('role', 'option');
    btn.onclick = () => {
      state.platformId = platform.id;
      state.message = '';
      render();
    };
    listEl.appendChild(btn);
  }

  const detail = document.createElement('div');
  detail.className = 'export-detail';
  bodyEl = document.createElement('div');
  bodyEl.className = 'export-body';
  const filesH = document.createElement('h4');
  filesH.textContent = 'Files';
  filesEl = document.createElement('ul');
  filesEl.className = 'export-files';
  detail.append(bodyEl, filesH, filesEl);

  grid.append(listEl, detail);

  errorEl = document.createElement('p');
  errorEl.className = 'export-error';
  errorEl.hidden = true;

  const actions = document.createElement('div');
  actions.className = 'export-actions';
  const close = document.createElement('button');
  close.type = 'button';
  close.className = 'secondary';
  close.textContent = 'Close';
  close.onclick = () => dialog.close();
  downloadBtn = document.createElement('button');
  downloadBtn.type = 'button';
  downloadBtn.textContent = 'Download ZIP';
  downloadBtn.onclick = () => download();
  actions.append(close, downloadBtn);

  dialog.append(head, grid, errorEl, actions);
  dialog.addEventListener('cancel', (event) => {
    if (state.busy) event.preventDefault();
  });
  document.body.appendChild(dialog);
}

async function download() {
  const platform = platformById(state.platformId);
  const src = state.sourcePath;
  if (!platform || !src || !/\.prg$/i.test(src) || state.busy) return;
  state.busy = true;
  state.message = '';
  downloadBtn.textContent = 'Compiling…';
  render();
  try {
    const compiled = await state.compile(src);
    if (!compiled || !compiled.ok) {
      state.message = 'Compile failed. The ZIP was not downloaded.';
      return;
    }
    const dcb = state.vfs.read(compiled.path);
    if (!dcb) {
      state.message = 'Compiler wrote no DCB.';
      return;
    }
    const game = collectGameFiles(state.vfs.snapshot(), src, dcb);
    const packed = buildPackage(platform, game, await key2joyBytes(), programName(src).replace(/\.prg$/i, ''));
    const name = zipFileName(programName(src), platform);
    state.saveBlob(name, zipStore(packed));
    state.log(`exported ${name} (${packed.length} files)`);
    dialog.close();
  } catch (err) {
    errorEl.hidden = false;
    errorEl.textContent = err && err.message ? err.message : String(err);
  } finally {
    state.busy = false;
    downloadBtn.textContent = 'Download ZIP';
    if (dialog.open) render();
  }
}

export function openExportDialog(api) {
  ensure();
  state = {
    ...state,
    vfs: api.vfs,
    compile: api.compile,
    saveBlob: api.saveBlob,
    log: api.log,
    sourcePath: api.sourcePath || '',
    busy: false,
    message: ''
  };
  if (api.platformId && platformById(api.platformId)) state.platformId = api.platformId;
  downloadBtn.textContent = 'Download ZIP';
  render();
  if (!dialog.open) dialog.showModal();
  const selected = listEl.querySelector('.export-platform.active');
  if (selected) selected.scrollIntoView({ block: 'nearest' });
}
