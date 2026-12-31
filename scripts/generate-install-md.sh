#!/usr/bin/env bash
set -euo pipefail

artifact="${1:?artifact name is required}"
output_dir="${2:?output directory is required}"
# The package's file name and title, and what bgdi is: interpreter, native
# (a game built native, doc/native.md) or standalone (one without the
# interpreter).
package="${3:-bennugd64}"
title="${4:-BennuGD64}"
build="${5:-interpreter}"

case "${artifact}" in
  *-linux-*)
    platform="Linux"
    install='Run `./bgdi main.dcb`. Use `./bgdc source.prg` to compile BennuGD programs.'
    data='Place the DCB and its assets together in a writable game directory.'
    ;;
  *-windows-*)
    platform="Windows"
    install='Run `bgdi.exe main.dcb`. Use `bgdc.exe source.prg` to compile BennuGD programs.'
    data='Place the DCB and its assets together in a writable game directory.'
    ;;
  *-macos-*)
    platform="macOS"
    install='Run `./bgdi main.dcb`. Use `./bgdc source.prg` to compile BennuGD programs.'
    data='Place the DCB and its assets together in a writable game directory.'
    ;;
  *-web-wasm32-*)
    platform="WebAssembly browser"
    install='Serve this directory over HTTP and open `index.html`; loading it directly with a `file://` URL is not supported.'
    data='The archive includes the browser interpreter and Web IDE under `ide/`, with compiler and sample assets.'
    ;;
  *-wasi-wasm32-*)
    platform="WASI"
    install='Run `wasmtime --dir=. ./bgdc.wasm -- -o out.dcb in.prg`.'
    data='Grant additional directories to the WASI runtime when source files or output live outside this folder.'
    ;;
  *-android-arm64-*)
    platform="Android arm64"
    install='Install `bennugd64.apk` on an arm64-v8a device running Android API 28 or newer.'
    data='Place `main.dcb` and game assets in `/sdcard/Android/data/org.bennugd.player/files/` after the first launch. Example:

```shell
adb push ports/shared/assets/demos/fire.dcb /sdcard/Android/data/org.bennugd.player/files/main.dcb
```

The archive also contains `libmain.so` and `libSDL3.so` for integration and diagnostics.'
    ;;
  *-switch-aarch64-*)
    platform="Nintendo Switch"
    install='Copy `bennugd64.nro` to `sdmc:/switch/bennugd64/` or send it with `nxlink`.'
    data='A `main.dcb` in `sdmc:/switch/bennugd64/` replaces the RomFS game. Put the game assets in that folder too. Delete it to run the bundled demo. `key2joy.cfg` ships in the NRO; the same folder overrides it. To ship the game inside the NRO instead, run `python3 repack.py bennugd64.nro -o game.nro --title "Game" --dcb game.dcb images sounds`, or `--root` for a folder that already contains `main.dcb`. `key2joy.cfg` stays unless that tree includes one.'
    ;;
  *-dreamcast-sh4-*)
    platform="Sega Dreamcast"
    install='Boot or burn `bennugd64.cdi`; developers can send `bgdi.elf` with `dc-tool`.'
    data='Rebuild the CDI when replacing the bundled DCB or assets.'
    ;;
  *-psp-mips-*)
    platform="PlayStation Portable"
    install='Copy the extracted BennuGD64 folder containing `EBOOT.PBP` to `ms0:/PSP/GAME/bennugd64/`.'
    data='Place `main.dcb` and game assets in the same folder.'
    ;;
  *-vita-arm-*)
    platform="PlayStation Vita"
    install='Install `bennugd64.vpk` on a homebrew-enabled Vita.'
    data='Place additional game data in `ux0:/data/bennugd64/`.'
    ;;
  *-tvos-simulator-arm64-*)
    platform="tvOS Simulator"
    install='On macOS, run `./sim-install.sh`. If needed, restore execute permission with `chmod +x sim-install.sh bgdi.app/bgdi`.'
    data='Place `main.dcb` at the `bgdi.app` root before installation.'
    ;;
  *-tvos-arm64-*)
    platform="Apple tvOS"
    install='Sign the unsigned `bgdi.app` with your Apple development identity, then deploy it to Apple TV.'
    data='Place `main.dcb` at the app root, or add it under `ports/tvos/assets/contents/` before rebuilding.'
    ;;
  *-ios-simulator-arm64-*)
    platform="iOS Simulator"
    install='On macOS, run `./sim-install.sh`. If needed, restore execute permission with `chmod +x sim-install.sh bgdi.app/bgdi`.'
    data='Place `main.dcb` at the `bgdi.app` root before installation.'
    ;;
  *-ios-arm64-*)
    platform="Apple iOS"
    install='Sign the unsigned `bgdi.app` with your Apple development identity, then deploy it to an iPhone or iPad.'
    data='Place `main.dcb` at the app root or in the app Documents directory.'
    ;;
  *-ps2-mips-*)
    platform="PlayStation 2"
    install='Open `bennugd64.iso` in PCSX2, boot it on a homebrew-enabled console, or open `bgdi.elf` through PCSX2 HostFS.'
    data='External game data can be loaded from `mass:/`; HostFS users can keep assets beside the ELF.'
    ;;
  *-ps3-ppu-*)
    platform="PlayStation 3"
    install='Install `bennugd64.pkg` on a CFW or homebrew-enabled PS3.'
    data='Place additional game data in `/dev_usb000/bennugd64/` or bundle it in `USRDIR`.'
    ;;
  *-ps4-x86_64-*)
    platform="PlayStation 4"
    install='Install `bennugd64.pkg` on a jailbroken PS4.'
    data='Place `main.dcb` and game assets in `/mnt/usb0/bennugd64/` or `/data/bennugd64/`.'
    ;;
  *-ps5-x86_64-*)
    platform="PlayStation 5"
    install='On firmware 13.60, load kstuff 1.13 and then ShadowMountPlus. Extract `bennugd64-ps5-title.zip` so `PPSA64001/` sits directly in `/data/homebrew/` or `/mnt/usb0/homebrew/`. Load `bgdi.elf` with an ELF loader.'
    data='Keep this layout inside the homebrew folder. `eboot.bin` and `libc.prx` must stay executable (`755`):

```text
PPSA64001/
├── eboot.bin
├── sce_sys/icon0.png
├── sce_sys/param.json
├── sce_module/libc.prx
├── sce_module/libc.prx.LICENSE.txt
└── data/main.dcb
```

Replace `data/main.dcb` to ship another game and put its assets under `data/`. For the standalone payload, put `main.dcb` and its assets next to the ELF or in `/mnt/usb0/bennugd64/`, `/data/bennugd64/`, or `/user/homebrew/bennugd64/`.'
    ;;
  *-xbox360-powerpc-*)
    platform="Xbox 360"
    install='Copy `xenon.elf` to the root of a FAT32 USB drive and boot it with XeLL Reloaded. This is a libXenon homebrew binary, not an XEX.'
    data='Place `main.dcb` and all game assets in `uda:/bennugd64/`. Additional USB devices are searched as `udb:` and `udc:`.'
    ;;
  *-xbox-i386-*)
    platform="Original Xbox"
    install='Open `'"${package}"'.iso` in [xemu](https://xemu.app/), or copy `default.xbe` to a softmodded Original Xbox game folder and launch it from a dashboard such as XBMC4Gamers or UnleashX.'
    data='Place `main.dcb` (or `SorR.dat`) and assets in `D:\bennugd64\` or beside the XBE on `D:\`. The sample ISO already embeds the demo `main.dcb` at the disc root.'
    ;;
  *-pandora-arm-*)
    platform="OpenPandora"
    install='Copy `bennugd64.pnd` to an application directory on the Pandora SD card, or run `./bgdi` directly.'
    data='For direct execution, place `main.dcb` and its assets beside `bgdi`.'
    ;;
  *-zeebo-arm-*)
    platform="Zeebo"
    install='Copy `mif/` and `mod/` to the root of the SD card (`sd:/mif/bgdi.mif` and `sd:/mod/bgdi/bgdi.mod`). On the console, open EMAPPLET, Field Test, Memory Copy. `bgdi.elf` is the little-endian ARMv6 ELF that was packed into the module.'
    data='`main.dcb` is already in `mod/bgdi/`. Saves belong in `mod/bgdi/udata/`. Copy this console'"'"'s test signature to `mod/bgdi/bgdi.sig`; that file is issued for the handset IMEI and is not part of this package.'
    ;;
  *-wii-powerpc-*)
    platform="Nintendo Wii"
    install='Copy the included `apps/bennugd64/` folder to the SD card and launch it from the Homebrew Channel.'
    data='Place `main.dcb` and game assets in `sd:/apps/bennugd64/`.'
    ;;
  *)
    echo "Unsupported release artifact: ${artifact}" >&2
    exit 1
    ;;
esac

# Static desktop and web packages also carry the IDE interpreter.
if [[ -e "${output_dir}/bgdi-debug" || -e "${output_dir}/bgdi-debug.exe" ]]; then
  install+=' `bgdi-debug` is the same interpreter with the IDE integrations: `bgdi-dap` and IDEs start it with `--debug` or `--embedded`.'
elif [[ -e "${output_dir}/bgdi-debug.js" ]]; then
  install+=' `bgdi-debug.js` is the interpreter with the `--debug` protocol for IDE hosts.'
fi
if [[ -e "${output_dir}/bgdp" || -e "${output_dir}/bgdp.exe" ]]; then
  install+=' `bgdp game.dcb` prints the engine and version of a DCB; `bgdp -c` lists its bytecode with the source lines of `bgdc -g`, and `bgdp --dump` lists it as `bgdi` traces it.'
fi
if [[ -e "${output_dir}/bgdc-lsp" || -e "${output_dir}/bgdc-lsp.exe" ]]; then
  install+=' `bgdc-lsp` is the language server that editors start for completion, go to definition and errors.'
fi

if [[ "${artifact}" == *-libretro ]]; then
  install='Load `bennugd_libretro` in RetroArch (`.so` / `.dll` / `.dylib` on desktop and Android, static `.a` on most consoles) and open a `.dcb` / `.dat` game.'
  data='Place the DCB and its assets together; RetroArch serves files from the selected game directory.'
  linkage='This is a libretro core. BennuGD modules are linked into `bennugd_libretro`.'
elif [[ "${artifact}" == *-shared ]]; then
  linkage='This is a shared build. Keep the `modules/` directory beside the interpreter.'
else
  linkage='This is a static build. BennuGD modules are linked into the interpreter.'
fi

# A native game holds its program: no main.dcb to place, and none is read.
if [[ "${build}" == native || "${build}" == standalone ]]; then
  data='`'"${title}"'` is built native: its program, and the files embedded with it, are inside the executable, so the package has no `main.dcb` and the game does not read one.'
  if [[ "${artifact}" == *-zeebo-arm-* ]]; then
    data+=' Saves belong in `mod/bgdi/udata/`. Copy this console'"'"'s test signature to `mod/bgdi/bgdi.sig`; that file is issued for the handset IMEI and is not part of this package.'
  fi
  if [[ "${build}" == standalone ]]; then
    linkage='This is a static build of the game, without the interpreter: the modules it imports are linked into it.'
  else
    linkage='This is a static build of the game: the interpreter and the BennuGD modules are linked into it.'
  fi
else
  title="BennuGD64"
fi

cat > "${output_dir}/INSTALL.md" <<EOF
# Installing ${title} on ${platform}

## Installation

${install}

## Game data

${data}

## Build layout

${linkage}

Third-party libraries are linked statically where supported. Platform graphics,
audio, system libraries, homebrew loaders, signing tools, or runtimes may still
be required.
EOF
