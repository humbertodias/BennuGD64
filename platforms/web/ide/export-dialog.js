/* Export dialog: platform notes, then two downloads.
 * runtime-<platform> is the matching BennuGD64 release.
 * game.zip is the compiled project. The user combines them. */

import { zipStore } from './zip.js';
import {
  PLATFORMS,
  platformById,
  collectGameFiles,
  buildPackage
} from './export-platforms.js';

const RELEASE_API = 'https://api.github.com/repos/humbertodias/BennuGD64/releases/latest';

const RUNTIME_SUFFIX = {
  linux: ['linux-x86_64-static.tar.gz'],
  windows: ['windows-x86_64-static.zip'],
  macos: ['macos-arm64-static.tar.gz', 'macos-x86_64-static.tar.gz'],
  web: ['web-wasm32-static.zip'],
  wasi: ['wasi-wasm32-static.zip'],
  libretro: [
    'linux-x86_64-libretro.tar.gz',
    'windows-x86_64-libretro.zip',
    'macos-arm64-libretro.tar.gz',
    'macos-x86_64-libretro.tar.gz'
  ],
  android: ['android-arm64-static.zip'],
  ios: ['ios-arm64-static.zip'],
  'ios-simulator': ['ios-simulator-arm64-static.zip'],
  tvos: ['tvos-arm64-static.zip'],
  'tvos-simulator': ['tvos-simulator-arm64-static.zip'],
  psp: ['psp-mips-static.zip'],
  vita: ['vita-arm-static.zip'],
  pandora: ['pandora-arm-static.zip'],
  zeebo: ['zeebo-arm-static.zip'],
  switch: ['switch-aarch64-static.zip'],
  wii: ['wii-powerpc-static.zip'],
  dreamcast: ['dreamcast-sh4-static.zip'],
  ps2: ['ps2-mips-static.zip'],
  ps3: ['ps3-ppu-static.zip'],
  ps4: ['ps4-x86_64-static.zip'],
  ps5: ['ps5-x86_64-static.zip'],
  xbox: ['xbox-i386-static.zip'],
  xbox360: ['xbox360-powerpc-static.zip']
};

let latestPromise;

function latestRelease() {
  if (!latestPromise) {
    latestPromise = fetch(RELEASE_API)
      .then(async (res) => {
        if (!res.ok) throw new Error('Could not read the latest BennuGD64 release (' + res.status + ').');
        return res.json();
      })
      .catch((err) => {
        latestPromise = null;
        throw err;
      });
  }
  return latestPromise;
}

function runtimeFilename(platformId, assetName) {
  const ext = assetName.endsWith('.tar.gz') ? '.tar.gz' : '.zip';
  if (platformId === 'macos') {
    const arch = assetName.includes('-arm64-') ? 'arm64' : 'x86_64';
    return `runtime-macos-${arch}${ext}`;
  }
  if (platformId === 'libretro') {
    const match = assetName.match(/-((?:linux|windows|macos)-[a-z0-9_]+)-libretro\./);
    return `runtime-libretro-${match ? match[1] : 'core'}${ext}`;
  }
  return `runtime-${platformId}${ext}`;
}

function runtimeLabels(platform) {
  return (RUNTIME_SUFFIX[platform.id] || []).map((suffix) => runtimeFilename(platform.id, suffix));
}

function pickRuntimes(platform, release) {
  const suffixes = RUNTIME_SUFFIX[platform.id] || [];
  const assets = release.assets || [];
  return suffixes.map((suffix) => {
    const asset = assets.find((item) => item.name && item.name.endsWith('-' + suffix));
    return asset ? { asset, filename: runtimeFilename(platform.id, asset.name) } : null;
  }).filter(Boolean);
}

function saveRuntime(url, filename) {
  const a = document.createElement('a');
  a.href = url;
  a.download = filename;
  a.rel = 'noopener';
  document.body.appendChild(a);
  a.click();
  a.remove();
}

let dialog;
let listEl;
let bodyEl;
let filesEl;
let errorEl;
let menuBtn;
let menuList;
let runtimeItem;
let gameItem;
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
  const how = document.createElement('p');
  const labels = runtimeLabels(platform);
  fillText(
    how,
    `Install ${labels.join(' and ') || 'the runtime'} on ${platform.name}. Unzip game.zip over that install to replace the game.`
  );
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
  containsH.textContent = 'game.zip';
  const contains = document.createElement('p');
  fillText(contains, platform.contains);
  bodyEl.append(title, how, about, runtimeH, runtime, stepsH, steps, containsH, contains);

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
  menuBtn.disabled = state.busy;
  runtimeItem.disabled = state.busy;
  gameItem.disabled = !ready || state.busy;
  if (state.message) {
    errorEl.hidden = false;
    errorEl.textContent = state.message;
  } else if (!ready) {
    errorEl.hidden = false;
    errorEl.textContent = 'Open a .prg file to download the game. The runtime can be downloaded now.';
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
  intro.textContent = 'Install the runtime on the platform. Unzip game.zip over that install to replace the game.';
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
  filesH.textContent = 'Contents';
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
  const menu = document.createElement('div');
  menu.className = 'export-menu';
  menuBtn = document.createElement('button');
  menuBtn.type = 'button';
  menuBtn.textContent = 'Download';
  menuBtn.setAttribute('aria-haspopup', 'menu');
  menuBtn.setAttribute('aria-expanded', 'false');
  menuBtn.onclick = () => setMenu(menuList.hidden);
  menuList = document.createElement('div');
  menuList.className = 'export-menu-list';
  menuList.hidden = true;
  menuList.setAttribute('role', 'menu');
  runtimeItem = document.createElement('button');
  runtimeItem.type = 'button';
  runtimeItem.textContent = 'runtime';
  runtimeItem.setAttribute('role', 'menuitem');
  runtimeItem.onclick = () => {
    setMenu(false);
    downloadRuntime();
  };
  gameItem = document.createElement('button');
  gameItem.type = 'button';
  gameItem.textContent = 'game';
  gameItem.setAttribute('role', 'menuitem');
  gameItem.onclick = () => {
    setMenu(false);
    downloadGame();
  };
  menuList.append(runtimeItem, gameItem);
  menu.append(menuBtn, menuList);
  actions.append(close, menu);
  dialog.addEventListener('click', (event) => {
    if (!menu.contains(event.target)) setMenu(false);
  });

  dialog.append(head, grid, errorEl, actions);
  dialog.addEventListener('cancel', (event) => {
    if (state.busy) event.preventDefault();
  });
  document.body.appendChild(dialog);
}

function setMenu(open) {
  menuList.hidden = !open;
  menuBtn.setAttribute('aria-expanded', open ? 'true' : 'false');
}

async function downloadRuntime() {
  const platform = platformById(state.platformId);
  if (!platform || state.busy) return;
  state.busy = true;
  state.message = '';
  menuBtn.textContent = 'Downloading…';
  render();
  try {
    const release = await latestRelease();
    const runtimes = pickRuntimes(platform, release);
    if (!runtimes.length) {
      state.message = `Release ${release.tag_name || ''} has no runtime for ${platform.name}.`;
      return;
    }
    for (const item of runtimes) saveRuntime(item.asset.browser_download_url, item.filename);
    state.log('downloaded ' + runtimes.map((item) => item.filename).join(', '));
  } catch (err) {
    errorEl.hidden = false;
    errorEl.textContent = err && err.message ? err.message : String(err);
  } finally {
    state.busy = false;
    menuBtn.textContent = 'Download';
    if (dialog.open) render();
  }
}

async function downloadGame() {
  const platform = platformById(state.platformId);
  const src = state.sourcePath;
  if (!platform || !src || !/\.prg$/i.test(src) || state.busy) return;
  state.busy = true;
  state.message = '';
  menuBtn.textContent = 'Compiling…';
  render();
  try {
    const compiled = await state.compile(src);
    if (!compiled || !compiled.ok) {
      state.message = 'Compile failed. game.zip was not downloaded.';
      return;
    }
    const dcb = state.vfs.read(compiled.path);
    if (!dcb) {
      state.message = 'Compiler wrote no DCB.';
      return;
    }
    const game = collectGameFiles(state.vfs.snapshot(), src, dcb);
    const packed = buildPackage(platform, game, await key2joyBytes(), programName(src).replace(/\.prg$/i, ''));
    state.saveBlob('game.zip', zipStore(packed));
    state.log(`exported game.zip (${packed.length} files)`);
  } catch (err) {
    errorEl.hidden = false;
    errorEl.textContent = err && err.message ? err.message : String(err);
  } finally {
    state.busy = false;
    menuBtn.textContent = 'Download';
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
  menuBtn.textContent = 'Download';
  setMenu(false);
  render();
  if (!dialog.open) dialog.showModal();
  const selected = listEl.querySelector('.export-platform.active');
  if (selected) selected.scrollIntoView({ block: 'nearest' });
}
