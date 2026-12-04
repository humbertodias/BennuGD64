/* Game packs for every release target. The ZIP is main.dcb plus assets
 * in that platform's install layout. Interpreter binaries stay in the
 * matching BennuGD64 release. */

const enc = new TextEncoder();

export const PLATFORMS = [
  {
    id: 'linux',
    group: 'Desktop',
    name: 'Linux',
    roots: [''],
    about: 'Native bgdi from the Linux release runs this DCB.',
    runtime: 'Use bgdi and, if you still have sources, bgdc from the Linux archive.',
    steps: [
      'Extract the Linux release.',
      'Copy this ZIP’s files next to bgdi.',
      'Run ./bgdi main.dcb.'
    ],
    contains: 'main.dcb and the project assets at the archive root, beside where bgdi should sit.'
  },
  {
    id: 'windows',
    group: 'Desktop',
    name: 'Windows',
    roots: [''],
    about: 'bgdi.exe from the Windows release runs this DCB.',
    runtime: 'Use bgdi.exe from the Windows archive.',
    steps: [
      'Extract the Windows release.',
      'Copy this ZIP’s files next to bgdi.exe.',
      'Run bgdi.exe main.dcb.'
    ],
    contains: 'main.dcb and the project assets at the archive root.'
  },
  {
    id: 'macos',
    group: 'Desktop',
    name: 'macOS',
    roots: [''],
    about: 'Native bgdi from the macOS release runs this DCB.',
    runtime: 'Use bgdi from the macOS archive.',
    steps: [
      'Extract the macOS release.',
      'Copy this ZIP’s files next to bgdi.',
      'Run ./bgdi main.dcb.'
    ],
    contains: 'main.dcb and the project assets at the archive root.'
  },
  {
    id: 'web',
    group: 'Desktop',
    name: 'Web player',
    roots: [''],
    about: 'The browser player already on this site runs the same DCB.',
    runtime: 'No extra interpreter. The site player is bgdi.',
    steps: [
      'Unzip this archive.',
      'Open the player (the site root, not this IDE).',
      'Drop the folder, or main.dcb plus its assets, onto the page.'
    ],
    contains: 'main.dcb and the project assets. Serve them over HTTP; a file:// URL will not load the player.'
  },
  {
    id: 'wasi',
    group: 'Desktop',
    name: 'WASI',
    roots: [''],
    about: 'The WASI release is the compiler, bgdc.wasm. This ZIP is the game it would emit.',
    runtime: 'Run the DCB with a native bgdi or the web player. wasmtime hosts bgdc.wasm, not the interpreter.',
    steps: [
      'Keep main.dcb and the assets in one directory.',
      'Compile sources again with wasmtime --dir=. ./bgdc.wasm -- -o main.dcb source.prg when you need a rebuild outside the IDE.'
    ],
    contains: 'main.dcb and the project assets.'
  },
  {
    id: 'libretro',
    group: 'Desktop',
    name: 'libretro',
    roots: [''],
    about: 'RetroArch loads the bennugd_libretro core and opens a DCB as the game.',
    runtime: 'Use bennugd_libretro from a libretro release (.so, .dll, .dylib, or a static .a on consoles).',
    steps: [
      'Install the core in RetroArch.',
      'Unzip this archive.',
      'Open main.dcb. Leave the assets in the same directory.'
    ],
    contains: 'main.dcb and the project assets in one game directory.'
  },
  {
    id: 'android',
    group: 'Mobile',
    name: 'Android',
    roots: ['Android/data/org.bennugd.player/files'],
    about: 'arm64-v8a, Android API 28 or newer. The APK reads main.dcb from app-specific storage.',
    runtime: 'Install bennugd64.apk from the Android release, then launch it once so the storage directory exists.',
    steps: [
      'Install bennugd64.apk and open it once.',
      'Copy Android/data/org.bennugd.player/files/ from this ZIP onto the device.',
      'adb push files/. /sdcard/Android/data/org.bennugd.player/files/'
    ],
    contains: 'main.dcb and assets under Android/data/org.bennugd.player/files/.'
  },
  {
    id: 'ios',
    group: 'Mobile',
    name: 'iOS',
    roots: [''],
    about: 'Unsigned bgdi.app for a device. Sign it before installing.',
    runtime: 'Use bgdi.app from the iOS device release.',
    steps: [
      'Copy main.dcb and the assets into bgdi.app, or into the app Documents directory after install.',
      'Sign the app with your Apple development identity and deploy it to the iPhone or iPad.'
    ],
    contains: 'main.dcb and the project assets, ready to drop at the app root.'
  },
  {
    id: 'ios-simulator',
    group: 'Mobile',
    name: 'iOS Simulator',
    roots: [''],
    about: 'Simulator build. Install it with sim-install.sh on macOS.',
    runtime: 'Use the iOS Simulator release (bgdi.app and sim-install.sh).',
    steps: [
      'Copy main.dcb and the assets into bgdi.app before installation.',
      'On macOS, run ./sim-install.sh. Restore the executable bit with chmod +x sim-install.sh bgdi.app/bgdi if the copy dropped it.'
    ],
    contains: 'main.dcb and the project assets for the app root.'
  },
  {
    id: 'tvos',
    group: 'Mobile',
    name: 'tvOS',
    roots: [''],
    about: 'Unsigned bgdi.app for Apple TV. This is an appletvos build, not a Simulator app.',
    runtime: 'Use bgdi.app from the tvOS device release.',
    steps: [
      'Copy main.dcb and the assets into bgdi.app.',
      'Sign with your Apple development identity and deploy to Apple TV.'
    ],
    contains: 'main.dcb and the project assets for the app root.'
  },
  {
    id: 'tvos-simulator',
    group: 'Mobile',
    name: 'tvOS Simulator',
    roots: [''],
    about: 'Simulator build. Install it with sim-install.sh on macOS.',
    runtime: 'Use the tvOS Simulator release (bgdi.app and sim-install.sh).',
    steps: [
      'Copy main.dcb and the assets into bgdi.app before installation.',
      'On macOS, run ./sim-install.sh. Restore the executable bit with chmod +x sim-install.sh bgdi.app/bgdi if the copy dropped it.'
    ],
    contains: 'main.dcb and the project assets for the app root.'
  },
  {
    id: 'psp',
    group: 'Handheld',
    name: 'PlayStation Portable',
    roots: ['PSP/GAME/bennugd64'],
    about: 'Homebrew PSP or PPSSPP. The game sits next to EBOOT.PBP.',
    runtime: 'Copy EBOOT.PBP from the PSP release into PSP/GAME/bennugd64/.',
    steps: [
      'Unzip this archive so you have PSP/GAME/bennugd64/.',
      'Put the release EBOOT.PBP in that same folder.',
      'Copy the folder to ms0:/PSP/GAME/bennugd64/ or open EBOOT.PBP in PPSSPP.'
    ],
    contains: 'main.dcb and assets under PSP/GAME/bennugd64/. EBOOT.PBP stays in the release.'
  },
  {
    id: 'vita',
    group: 'Handheld',
    name: 'PlayStation Vita',
    roots: ['data/bennugd64'],
    key2joy: true,
    about: 'Homebrew-enabled Vita. A DCB in ux0:/data/bennugd64/ replaces the one inside the VPK.',
    runtime: 'Install bennugd64.vpk from the Vita release first.',
    steps: [
      'Install bennugd64.vpk.',
      'Copy data/bennugd64/ from this ZIP to ux0:/data/bennugd64/.',
      'Delete that main.dcb when you want the VPK’s bundled game again.'
    ],
    contains: 'main.dcb, assets, and key2joy.cfg under data/bennugd64/.'
  },
  {
    id: 'pandora',
    group: 'Handheld',
    name: 'OpenPandora',
    roots: [''],
    about: 'Run ./bgdi beside these files, or rebuild bennugd64.pnd to embed them.',
    runtime: 'Use bgdi or bennugd64.pnd from the Pandora release. The PND already contains its own main.dcb.',
    steps: [
      'For a loose build, copy this ZIP’s files next to bgdi and run ./bgdi.',
      'The release .pnd keeps running its bundled DCB until the squashfs is rebuilt with this main.dcb.'
    ],
    contains: 'main.dcb and the project assets.'
  },
  {
    id: 'zeebo',
    group: 'Handheld',
    name: 'Zeebo',
    roots: ['mod/bgdi'],
    key2joy: true,
    about: 'Copy mif/ and mod/ from the Zeebo release to the SD card, then replace the game under mod/bgdi/.',
    runtime: 'The release has sd:/mif/bgdi.mif and sd:/mod/bgdi/bgdi.mod. This handset’s bgdi.sig is not in the package.',
    steps: [
      'Copy the release mif/ and mod/ folders to the SD card root.',
      'Replace sd:/mod/bgdi/main.dcb with this ZIP’s mod/bgdi/main.dcb and copy the assets beside it.',
      'Put this console’s test signature at mod/bgdi/bgdi.sig. Saves go in mod/bgdi/udata/.',
      'On the console, open EMAPPLET, Field Test, Memory Copy.'
    ],
    contains: 'main.dcb and assets under mod/bgdi/. bgdi.mod and bgdi.sig stay on the card.'
  },
  {
    id: 'switch',
    group: 'Consoles',
    name: 'Nintendo Switch',
    roots: ['switch/bennugd64'],
    about: 'Homebrew Switch. The release NRO opens romfs:/main.dcb before a file on the SD card.',
    runtime: 'Copy bennugd64.nro from the Switch release to sdmc:/switch/bennugd64/, or send it with nxlink.',
    steps: [
      'Copy switch/bennugd64/ from this ZIP to sdmc:/switch/bennugd64/, next to the NRO.',
      'Assets in that folder are on the search path.',
      'The bundled NRO still starts romfs:/main.dcb. Booting this main.dcb needs an NRO built without a RomFS DCB, or a launch argument that names the SD file.',
      'Or pack that same folder into the NRO: python3 repack.py bennugd64.nro -o game.nro --title "Game" --root switch/bennugd64',
      'Copy game.nro to sdmc:/switch/, or send it with nxlink. A main.dcb already in sdmc:/switch/bennugd64/ is loaded instead of the game inside the NRO.'
    ],
    contains: 'main.dcb and assets under switch/bennugd64/.'
  },
  {
    id: 'wii',
    group: 'Consoles',
    name: 'Nintendo Wii',
    roots: ['apps/bennugd64'],
    key2joy: true,
    about: 'Homebrew Channel. The interpreter loads sd:/apps/bennugd64/main.dcb.',
    runtime: 'Copy boot.dol, icon.png, and meta.xml from the Wii release into apps/bennugd64/ if this folder does not already have them.',
    steps: [
      'Merge apps/bennugd64/ from this ZIP onto the SD card at sd:/apps/bennugd64/.',
      'Leave boot.dol from the release in that folder.',
      'Launch BennuGD64 from the Homebrew Channel.'
    ],
    contains: 'main.dcb, assets, and key2joy.cfg under apps/bennugd64/. boot.dol stays in the release.'
  },
  {
    id: 'dreamcast',
    group: 'Consoles',
    name: 'Sega Dreamcast',
    roots: [''],
    about: 'The interpreter reads /cd/main.dcb. The release CDI already contains a demo.',
    runtime: 'Boot bennugd64.cdi from the Dreamcast release, or send bgdi.elf with dc-tool.',
    steps: [
      'These files are the replacement disc root.',
      'Rebuild the CDI to embed them. The published CDI keeps its own /cd/main.dcb.',
      'With dc-tool, the ELF also looks at /cd and /pc.'
    ],
    contains: 'main.dcb and the project assets for the disc root.'
  },
  {
    id: 'ps2',
    group: 'Consoles',
    name: 'PlayStation 2',
    roots: ['', 'bennugd64'],
    key2joy: true,
    about: 'Open the ISO in PCSX2, boot it on a homebrew console, or load bgdi.elf through HostFS.',
    runtime: 'Use bennugd64.iso or bgdi.elf from the PS2 release. The ISO already embeds a demo at the disc root.',
    steps: [
      'For USB, copy main.dcb from the ZIP root to mass:/main.dcb and the assets beside it.',
      'For PCSX2 HostFS, keep main.dcb next to bgdi.elf.',
      'key2joy.cfg is also under bennugd64/ (mass:bennugd64/key2joy.cfg and host:bennugd64/key2joy.cfg).'
    ],
    contains: 'main.dcb and assets at the ZIP root and again under bennugd64/.'
  },
  {
    id: 'ps3',
    group: 'Consoles',
    name: 'PlayStation 3',
    roots: ['bennugd64'],
    key2joy: true,
    about: 'Install the PKG on a CFW or homebrew-enabled PS3, then override the game from USB.',
    runtime: 'Install bennugd64.pkg from the PS3 release. Title id BGD300001.',
    steps: [
      'Install bennugd64.pkg.',
      'Copy bennugd64/ from this ZIP to /dev_usb000/bennugd64/ or /dev_hdd0/tmp/bennugd64/.',
      'That main.dcb is opened before the copy inside the PKG.'
    ],
    contains: 'main.dcb, assets, and key2joy.cfg under bennugd64/.'
  },
  {
    id: 'ps4',
    group: 'Consoles',
    name: 'PlayStation 4',
    roots: ['bennugd64'],
    key2joy: true,
    about: 'Jailbroken PS4. The PKG’s /app0/main.dcb loses to a USB or data copy.',
    runtime: 'Install bennugd64.pkg from the PS4 release.',
    steps: [
      'Install bennugd64.pkg.',
      'Copy bennugd64/ from this ZIP to /mnt/usb0/bennugd64/ or /data/bennugd64/.'
    ],
    contains: 'main.dcb, assets, and key2joy.cfg under bennugd64/.'
  },
  {
    id: 'ps5',
    group: 'Consoles',
    name: 'PlayStation 5',
    roots: ['PPSA64001/data', 'bennugd64'],
    key2joy: true,
    about: 'Firmware 13.60. Load kstuff 1.13, then ShadowMountPlus. ShadowMountPlus scans /data/homebrew/ and /mnt/usb0/homebrew/ through /mnt/usb7/homebrew/.',
    runtime: 'Extract bennugd64-ps5-title.zip from the PS5 release so PPSA64001/ sits directly in /data/homebrew/ or /mnt/usb0/homebrew/. eboot.bin and libc.prx must stay mode 755. bgdi.elf in that same release is the standalone payload.',
    steps: [
      'Copy PPSA64001/data/ from this ZIP over the title’s data/ folder. Do not replace eboot.bin or sce_module/libc.prx.',
      'The title opens /data/homebrew/PPSA64001/data/main.dcb after the USB and /data/bennugd64/ copies.',
      'For an ELF loader, copy bennugd64/ to /mnt/usb0/bennugd64/, /data/bennugd64/, or /user/homebrew/bennugd64/ and load bgdi.elf.'
    ],
    contains: 'The game twice: PPSA64001/data/ for the native title, and bennugd64/ for the payload. eboot.bin, libc.prx, and bgdi.elf stay in the release. A ZIP that drops the executable bit on eboot.bin or libc.prx will not boot, so this archive does not repack those files.'
  },
  {
    id: 'xbox',
    group: 'Consoles',
    name: 'Original Xbox',
    roots: ['bennugd64'],
    key2joy: true,
    about: 'Open the ISO in xemu, or copy default.xbe to a game folder on a softmodded Xbox.',
    runtime: 'Use bennugd64.iso or default.xbe from the Xbox release. The sample ISO already embeds a demo at the disc root.',
    steps: [
      'Copy bennugd64/ from this ZIP to D:\\bennugd64\\ or E:\\bennugd64\\.',
      'The interpreter also accepts main.dcb beside default.xbe on D:\\ or E:\\.',
      'Launch default.xbe from a dashboard such as XBMC4Gamers or UnleashX, or boot the ISO in xemu.'
    ],
    contains: 'main.dcb, assets, and key2joy.cfg under bennugd64/.'
  },
  {
    id: 'xbox360',
    group: 'Consoles',
    name: 'Xbox 360',
    roots: ['bennugd64'],
    key2joy: true,
    about: 'libXenon homebrew. This is xenon.elf, not an XEX.',
    runtime: 'Copy xenon.elf from the Xbox 360 release to the root of a FAT32 USB drive and boot it with XeLL Reloaded.',
    steps: [
      'Copy bennugd64/ from this ZIP to uda:/bennugd64/.',
      'udb: and udc: are searched the same way.'
    ],
    contains: 'main.dcb, assets, and key2joy.cfg under bennugd64/.'
  }
];

export function platformById(id) {
  return PLATFORMS.find((item) => item.id === id) || null;
}

export function collectGameFiles(files, sourcePath, dcbBytes) {
  const norm = String(sourcePath || '').replace(/\\/g, '/').replace(/^\/+/, '');
  const slash = norm.lastIndexOf('/');
  const prefix = slash >= 0 ? norm.slice(0, slash + 1) : '';
  const out = [];
  for (const [path, data] of Object.entries(files || {})) {
    if (prefix && !path.startsWith(prefix)) continue;
    const rel = prefix ? path.slice(prefix.length) : path;
    if (!rel || rel.endsWith('/')) continue;
    if (/\.(prg|dcb)$/i.test(rel.split('/').pop())) continue;
    out.push({ rel, data });
  }
  out.push({ rel: 'main.dcb', data: dcbBytes });
  out.sort((a, b) => a.rel.localeCompare(b.rel));
  return out;
}

export function installMarkdown(platform, programName) {
  const lines = [
    `# ${programName} for ${platform.name}`,
    '',
    'Unzip this archive over the installed runtime to replace the game.',
    '',
    platform.about,
    '',
    '## Interpreter',
    '',
    platform.runtime,
    '',
    '## Install',
    ''
  ];
  platform.steps.forEach((step, index) => {
    lines.push(`${index + 1}. ${step}`);
  });
  lines.push('', '## This ZIP', '', platform.contains, '');
  return lines.join('\n');
}

export function buildPackage(platform, gameFiles, key2joyBytes, programName) {
  const entries = [];
  const index = new Map();
  const add = (name, data) => {
    const prev = index.get(name);
    if (prev != null) {
      entries[prev] = { name, data };
      return;
    }
    index.set(name, entries.length);
    entries.push({ name, data });
  };
  const roots = platform.roots && platform.roots.length ? platform.roots : [''];
  const hasKey2joy = gameFiles.some((file) => file.rel === 'key2joy.cfg' || file.rel.endsWith('/key2joy.cfg'));
  for (const root of roots) {
    for (const file of gameFiles) {
      add(root ? `${root}/${file.rel}` : file.rel, file.data);
    }
    if (platform.key2joy && key2joyBytes && !hasKey2joy) {
      add(root ? `${root}/key2joy.cfg` : 'key2joy.cfg', key2joyBytes);
    }
  }
  add('INSTALL.md', enc.encode(installMarkdown(platform, programName || 'game')));
  return entries;
}

export function zipFileName(programName, platform) {
  const base = String(programName || 'game')
    .replace(/\.[^.]+$/, '')
    .replace(/[^A-Za-z0-9._-]+/g, '-')
    .replace(/^-+|-+$/g, '') || 'game';
  return `${base}-${platform.id}.zip`;
}
