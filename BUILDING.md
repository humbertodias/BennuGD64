# Building BennuGD64

## Layout

| Path | Role |
|------|------|
| `core/`, `modules/`, `3rdparty/` | Engine sources |
| `platforms/<target>/` | Packaging assets (Info.plist, Android project, web shell, SYSTEM.CNF, …) |
| `cmake/platforms/` | Per-target CMake options |
| `cmake/toolchains/` | Cross toolchains (osxcross, vitasdk, …) |
| `docker/` | Toolchain images |
| `scripts/` | `build.sh`, installers, and per-target helpers (`apple/`, `macos/`, `vita/`, `wii/`) |

## Docker (Linux, Windows, web, Android, Switch, Dreamcast, PSP, Vita, tvOS, iOS, PS2, PS3, PS4, Pandora, Zeebo, Wii, and macOS)

No local compiler, CMake, MinGW, Emscripten, Android SDK, devkitPro, KallistiOS, pspdev, vitasdk, ps2dev, ps3dev, OpenOrbis, Ångström toolchain, Zeebo GCC, or osxcross. Only [Docker](https://www.docker.com/get-started/).

```shell
bash scripts/build.sh linux
bash scripts/build.sh linux shared
bash scripts/build.sh linux libretro
bash scripts/build.sh wasm
bash scripts/build.sh android
bash scripts/build.sh switch
bash scripts/build.sh dreamcast
bash scripts/build.sh psp
bash scripts/build.sh vita
bash scripts/build.sh tvos
bash scripts/build.sh tvos simulator
bash scripts/build.sh ios
bash scripts/build.sh ios simulator
bash scripts/build.sh ps2
bash scripts/build.sh ps3
bash scripts/build.sh ps4
bash scripts/build.sh pandora
bash scripts/build.sh zeebo
bash scripts/build.sh wii
bash scripts/build.sh macos
bash scripts/build.sh macos arm64
bash scripts/build.sh macos arm64 shared
bash scripts/build.sh macos arm64 libretro
bash scripts/build.sh windows
bash scripts/build.sh windows shared
bash scripts/build.sh windows libretro
```

| Command | Image | Output |
|---------|-------|--------|
| `linux` / `linux shared` / `linux libretro` | `docker/Dockerfile.linux` (`--target linux`) | `dist/linux-{static,shared,libretro}/` |
| `wasm` / `wasm libretro` | `docker/Dockerfile.wasm` | `dist/web-wasm32-static/` or `dist/web-wasm32-libretro/` |
| `android` / `android libretro` | `docker/Dockerfile.android` | `dist/android-arm64-static/` (`bennugd64.apk`) or `dist/android-arm64-libretro/` |
| `switch` / `switch libretro` | `docker/Dockerfile.switch` | `dist/switch-aarch64-static/` (`bennugd64.nro`) or `dist/switch-aarch64-libretro/` |
| `dreamcast` | `docker/Dockerfile.dreamcast` | `dist/dreamcast-sh4-static/` (`bennugd64.cdi`) |
| `psp` | `docker/Dockerfile.psp` | `dist/psp-mips-static/` (`EBOOT.PBP`) |
| `vita` | `docker/Dockerfile.vita` | `dist/vita-arm-static/` (`bennugd64.vpk`) |
| `tvos` / `tvos device` | `docker/Dockerfile.tvos` | `dist/tvos-arm64-static/` (`bgdi.app`, unsigned **device**, osxcross) |
| `tvos simulator` | `docker/Dockerfile.tvos` | `dist/tvos-simulator-arm64-static/` (`bgdi.app` for Simulator, osxcross; Xcode on a Mac still works) |
| `ios` / `ios device` | `docker/Dockerfile.ios` | `dist/ios-arm64-static/` (`bgdi.app`, unsigned **device**, osxcross) |
| `ios simulator` | `docker/Dockerfile.ios` | `dist/ios-simulator-arm64-static/` (`bgdi.app` for Simulator, osxcross; Xcode on a Mac still works) |
| `ps2` | `docker/Dockerfile.ps2` | `dist/ps2-mips-static/` (`bgdi.elf`, `bennugd64.iso`) |
| `ps3` | `docker/Dockerfile.ps3` | `dist/ps3-ppu-static/` (`bennugd64.pkg`) |
| `ps4` | `docker/Dockerfile.ps4` | `dist/ps4-x86_64-static/` (`bennugd64.pkg`) |
| `ps5` | `docker/Dockerfile.ps5` | `dist/ps5-x86_64-static/` (`bennugd64-ps5-title.zip`) |
| `pandora` | `docker/Dockerfile.pandora` | `dist/pandora-arm-static/` (`bennugd64.pnd`) |
| `zeebo` | `docker/Dockerfile.zeebo` (`hldtux/zeebo-sdk`) | `dist/zeebo-arm-static/` (`bgdi.elf`) |
| `wii` | `docker/Dockerfile.wii` | `dist/wii-powerpc-static/` (`apps/bennugd64/boot.dol`) |
| `macos` / `macos shared` / `macos libretro` | `docker/Dockerfile.macos` | `dist/macos-x86_64-{static,shared,libretro}/` |
| `macos arm64` / `macos arm64 shared` / `macos arm64 libretro` | `docker/Dockerfile.macos` | `dist/macos-arm64-{static,shared,libretro}/` |
| `windows` / `windows shared` / `windows libretro` | `docker/Dockerfile.windows` | `dist/windows-x86_64-{static,shared,libretro}/` |

The images are toolchains only. `scripts/build.sh` builds the image, then `docker run` with the repo mounted and `cmake --preset` / `ctest --preset` (wasm: native `bgdc` + `emcmake` for `bgdi`; Android: native `bgdc` + NDK `libmain.so` + Gradle APK; Switch: native `bgdc` + libnx `bgdi.elf` + `elf2nro`; Dreamcast: native `bgdc` + KallistiOS `bgdi.elf` + `mkdcdisc`; PSP: native `bgdc` + pspdev `bgdi.elf` + `pack-pbp`; Vita: native `bgdc` + vitasdk `bgdi` + `vita-pack-vpk`; tvOS: native `bgdc` + osxcross `bgdi.app`; iOS: native `bgdc` + osxcross `bgdi.app`; PS2: native `bgdc` + ps2dev `bgdi.elf`; PS3: native `bgdc` + PSL1GHT `bgdi.elf` + `make_self_npdrm` / `pkg.py`; PS4: native `bgdc` + OpenOrbis `bgdi.elf` + `create-fself` / `PkgTool`; PS5: native `bgdc` + ps5-payload-sdk `bgdi.elf` + title folder zip; Pandora: native `bgdc` + Ångström `bgdi` + `mksquashfs`; Zeebo: native `bgdc` + arm-none-eabi `bgdi.elf` + `elf2mod`; Wii: native `bgdc` + libogc `bgdi.elf` + `elf2dol`). GitHub Actions uses the same Dockerfiles (`docker/build-push-action` + the same wrapper). Wasm native `bgdc` is `COMPILER_ONLY`.

## Libretro (RetroArch)

`scripts/build.sh <platform> libretro` installs `bennugd_libretro` under `dist/`. On desktop, load that core with RetroArch `-L` and a `.dcb` / `.dat` as content. Assets (FPG, WAV, …) must live in the same directory as the DCB.

```shell
bash scripts/build.sh macos arm64 libretro
/Applications/RetroArch.app/Contents/MacOS/RetroArch \
  -L dist/macos-arm64-libretro/bennugd_libretro.dylib \
  /path/to/game/main.dcb
```

```shell
bash scripts/build.sh linux libretro
retroarch -L dist/linux-libretro/bennugd_libretro.so /path/to/game/main.dcb
```

```shell
bash scripts/build.sh windows libretro
retroarch.exe -L dist/windows-x86_64-libretro/bennugd_libretro.dll C:\path\to\game\main.dcb
```

Intel Mac: `dist/macos-x86_64-libretro/bennugd_libretro.dylib`. Optional: copy `platforms/libretro/bennugd_libretro.info` next to the core if you install it into RetroArch’s `cores/` folder.

Android, iOS, and tvOS also produce a shared object/dylib. Consoles that cannot `dlopen` install a static `bennugd_libretro.a` for linking into a RetroArch build for that platform.

```shell
./scripts/build.sh linux shell
./scripts/build.sh android shell
./scripts/build.sh switch shell
./scripts/build.sh dreamcast shell
./scripts/build.sh psp shell
./scripts/build.sh vita shell
./scripts/build.sh tvos shell
./scripts/build.sh ios shell
./scripts/build.sh ps2 shell
./scripts/build.sh ps3 shell
./scripts/build.sh ps4 shell
./scripts/build.sh ps5 shell
./scripts/build.sh pandora shell
./scripts/build.sh zeebo shell
./scripts/build.sh wii shell
./scripts/build.sh macos shell
```

Zed and VS Code can attach to the same images via [Dev Containers](https://containers.dev/) (`.devcontainer/`). The default is the Linux toolchain; pick **Web (Emscripten)**, **Windows (MinGW)**, **Android (NDK)**, **Switch (devkitA64)**, **Dreamcast (KallistiOS)**, **PSP (pspdev)**, **PS Vita (vitasdk)**, **PS2 (ps2dev)**, **PS3 (PSL1GHT)**, **PS4 (OpenOrbis)**, **PS5 (payload SDK)**, **OpenPandora (Ångström)**, **Zeebo (arm-none-eabi)**, **Wii (devkitPPC)**, **macOS (osxcross)**, **tvOS (osxcross)**, or **iOS (osxcross)** in the config picker. The repo is mounted at `/src`, same as `build.sh`.

The first `macos` image build downloads a macOS SDK (Xcode license) and compiles [osxcross](https://github.com/tpoechtrager/osxcross); later runs reuse `bennugd64-macos`. SDL3 is built from FetchContent (not `osxcross-macports` / SDL2). SDK 10.10 is too old for SDL3; the image uses MacOSX 14.5 with deployment target 11.0.

Docker osxcross is the Linux → Mach-O path (`dist/macos-x86_64-*` or `dist/macos-arm64-*`). Shared macOS archives from the internet are quarantined; dyld then refuses `@rpath` dylibs. Run `./unquarantine.sh` from the extracted folder (it `xattr -cr`s the directory and execs `./bgdi`). On a copy that still fails: `codesign --force --sign - ./bgdi ./bgdc ./*.dylib ./modules/*.dylib`.

Pinned dependency versions live in `versions.env`. Native Linux packages are listed in `docker/Dockerfile.linux`.

With a local toolchain, `cmake --preset static` (or `make static`) configures, builds, installs, and runs CTest. On Darwin, `make` installs to `dist/macos-arm64-*`.

## Native CMake

A default CMake configure **downloads and compiles** zlib, libpng, SDL3 and SDL3_mixer
(`BENNUGD_BUNDLE_DEPS=ON`). The first configure needs network access.

You still need a C compiler, CMake 3.19+, Ninja, and OS development packages
that SDL3 links against (X11/Wayland/ALSA/Pulse on Linux; Xcode CLT on macOS;
MinGW-w64 on Windows). Presets in `CMakePresets.json`:

| Preset | Build dir | Notes |
|--------|-----------|--------|
| `static` / `shared` | `build-static` / `build-shared` | Host OS |
| `libretro` | `build-libretro` | Host `bennugd_libretro` core (static modules, dummy SDL) |
| `windows-libretro` | `build-windows-libretro` | MinGW-w64 `bennugd_libretro.dll` |
| `macos-x86_64-libretro` / `macos-arm64-libretro` | `build-macos-*-libretro` | osxcross `bennugd_libretro.dylib` |
| `windows-static` / `windows-shared` | `build-windows-*` | MinGW-w64 from Linux |
| `wasi` | `build-wasi` | `bgdc.wasm` |
| `wasm-host` | `build-host` | Native `bgdc` for wasm demos |
| `android-host` | `build-android-host` | Native `bgdc` for Android demo DCBs |
| `android-arm64` | `build-android-arm64` | NDK `libmain.so` (needs `ANDROID_NDK`) |
| `switch-host` | `build-switch-host` | Native `bgdc` for Switch demo DCBs |
| `switch-aarch64` | `build-switch-aarch64` | libnx `bgdi.elf` (needs `DEVKITPRO`) |
| `dreamcast-host` | `build-dreamcast-host` | Native `bgdc` for Dreamcast demo DCBs |
| `dreamcast-sh4` | `build-dreamcast-sh4` | KallistiOS `bgdi.elf` (needs `KOS_BASE`) |
| `psp-host` | `build-psp-host` | Native `bgdc` for PSP demo DCBs |
| `psp-mips` | `build-psp-mips` | pspdev `bgdi.elf` (needs `PSPDEV`) |
| `vita-host` | `build-vita-host` | Native `bgdc` for Vita demo DCBs |
| `vita-arm` | `build-vita-arm` | vitasdk `bgdi` (needs `VITASDK`) |
| `tvos-host` | `build-tvos-host` | Native `bgdc` for tvOS demo DCBs |
| `tvos-arm64` | `build-tvos-arm64` | osxcross `bgdi.app` (unsigned Apple TV) |
| `tvos-simulator-arm64` | `build-tvos-simulator-arm64` | osxcross `bgdi.app` (tvOS Simulator) |
| `tvos-simulator` | `build-tvos-simulator` | Xcode `bgdi.app` (tvOS Simulator, macOS host) |
| `ios-host` | `build-ios-host` | Native `bgdc` for iOS demo DCBs |
| `ios-arm64` | `build-ios-arm64` | osxcross `bgdi.app` (unsigned iPhone/iPad) |
| `ios-simulator-arm64` | `build-ios-simulator-arm64` | osxcross `bgdi.app` (iOS Simulator) |
| `ios-simulator` | `build-ios-simulator` | Xcode `bgdi.app` (iOS Simulator, macOS host) |
| `ps2-host` | `build-ps2-host` | Native `bgdc` for PS2 demo DCBs |
| `ps2-mips` | `build-ps2-mips` | ps2dev `bgdi.elf` (needs `PS2DEV`) |
| `ps3-host` | `build-ps3-host` | Native `bgdc` for PS3 demo DCBs |
| `ps3-ppu` | `build-ps3-ppu` | PSL1GHT `bgdi.elf` (needs `PS3DEV`) |
| `ps4-host` | `build-ps4-host` | Native `bgdc` for PS4 demo DCBs |
| `ps4-x86_64` | `build-ps4-x86_64` | OpenOrbis `bgdi.elf` (needs `OO_PS4_TOOLCHAIN`) |
| `ps5-host` | `build-ps5-host` | Native `bgdc` for PS5 demo DCBs |
| `ps5-x86_64` | `build-ps5-x86_64` | ps5-payload-sdk `bgdi.elf`, then `bennugd64-ps5-title.zip` (needs `PS5_PAYLOAD_SDK`) |
| `pandora-host` | `build-pandora-host` | Native `bgdc` for Pandora demo DCBs |
| `pandora-arm` | `build-pandora-arm` | Ångström `bgdi` (needs `TOOLCHAIN=/opt/openpandora`) |
| `zeebo-host` | `build-zeebo-host` | Native `bgdc` for Zeebo demo DCBs |
| `zeebo-arm` | `build-zeebo-arm` | arm-none-eabi `bgdi.elf` (needs `ZEEBO_TOOLCHAIN=/opt/zeebo`) |
| `wii-host` | `build-wii-host` | Native `bgdc` for Wii demo DCBs |
| `wii-powerpc` | `build-wii-powerpc` | libogc `bgdi.elf` (needs `DEVKITPRO`) |
| `macos-x86_64-static` / `macos-x86_64-shared` | `build-macos-x86_64-*` | osxcross `o64-clang` |
| `macos-arm64-static` / `macos-arm64-shared` | `build-macos-arm64-*` | osxcross `oa64-clang` |

Optional:

- OpenSSL, unless you set `USE_LIBDES` to use the bundled DES library
- System SDL3/zlib/libpng, if you pass `-DBENNUGD_BUNDLE_DEPS=OFF`

```shell
cmake --preset static
cmake --build --preset static
cmake --install build-static --prefix dist/bennugd64
ctest --preset static --output-on-failure
```

Shared modules: `--preset shared` (install prefix `dist/linux-shared` or `dist/macos-arm64-shared`).

Use system libraries instead of fetching them:

```shell
cmake --preset static -DBENNUGD_BUNDLE_DEPS=OFF
cmake --build --preset static
```

Binaries (static preset):

| Tool | Path |
|------|------|
| bgdc | `build-static/core/bgdc/src/bgdc` |
| bgdi | `build-static/core/bgdi/src/bgdi` |

CTest (`ctest --preset static`) checks the `bgdc`/`bgdi` banners and compiles `platforms/web/demo/hello.prg` to a `.dcb`. Shared presets skip the hello compile (modules live under `modules/` only after install). Windows cross-builds skip CTest (the `.exe` files cannot run on Linux).

## Version

By default CMake reads the version from Git:

- If `HEAD` is exactly a tag such as `1.2.3`, that tag is the version.
- Otherwise it uses `git describe --tags` (for example `1.2.3-4-gabc1234`).

That string is used in the `bgdc`/`bgdi` banners, the SDL window title, `BUILD_INFO.txt`, and archive names. Compiler macros (`__BGD__`, `__BGD_MINOR__`, `__BGD_PATCHLEVEL__`) take the `X.Y.Z` prefix (a leading `v` is ignored).

Override it at configure time:

```shell
cmake --preset static -DBENNUGD_VERSION=1.2.3
cmake --build --preset static
```

`scripts/build.sh` passes `git describe` as `BENNUGD_VERSION` unless you set that variable yourself.

## Install / package

`cmake --install` writes a relocatable tree (`bgdc`, `bgdi`, `libbgdrtm` next to them, plugins in `modules/`):

```shell
cmake --install build-static --prefix dist/bennugd64
```

Docker builds already install into `dist/<target>/`.

### CMake options

| Option | Default | Description |
|--------|---------|-------------|
| `BENNUGD_BUNDLE_DEPS` | ON | Fetch and build zlib, libpng, SDL3, SDL3_mixer |
| `BENNUGD_STATIC_DEPS` | OFF (ON when bundling) | Prefer static zlib/libpng/SDL3/SDL3_mixer |
| `BENNUGD_VERSION` | *(git tag)* | Override the version (see [Version](#version)); empty = tag on HEAD or `git describe` |
| `USE_LIBDES` | OFF | Use bundled DES instead of OpenSSL |
| `STATIC_MODULES` | ON | Link modules into `bgdi` (`OFF` builds shared `.so`/`.dll`) |
| `NO_SOUND` | OFF | Build without SDL3_mixer |
| `COMPILER_ONLY` | OFF | Build only `bgdc` (no `bgdi` / modules). Forced ON for WASI |
| `INTERPRETER_ONLY` | OFF | Build only `bgdi` (no `bgdc`). Used by the Emscripten, Android, tvOS, and iOS player builds |
| `BENNUGD_WASI` | OFF | Cross-compile `bgdc` to wasm32-wasip1 (downloads wasi-sdk if needed) |
| `BENNUGD_WASI_SDK_VERSION` | `33` | wasi-sdk major version to fetch when `BENNUGD_WASI=ON` |
| `BENNUGD_WASI_SDK_VERSION_FULL` | `33.0` | wasi-sdk full version (tarball name) |

## WebAssembly

There are two wasm targets. They use different toolchains and are not interchangeable:

| Artifact | Toolchain | What it is |
|----------|-----------|------------|
| `bgdc.wasm` | [wasi-sdk](https://github.com/WebAssembly/wasi-sdk) (WASI p1) | Cross-platform **compiler**. Run with Wasmtime (or any WASI runtime). |
| `bgdi.html` / `bgdi.wasm` | [Emscripten](https://emscripten.org/) | Browser **interpreter**. Needs a `.dcb` compiled ahead of time. |

### WASI compiler (`bgdc.wasm`)

CMake fetches [wasi-sdk](https://github.com/WebAssembly/wasi-sdk) into `.deps/` on the first configure (needs network). If `WASI_SDK_PATH` already points at an SDK with `bin/clang`, that install is used instead.

```shell
cmake --preset wasi
cmake --build --preset wasi
cmake --install build-wasi --prefix dist/wasi-wasm32-static
ctest --preset wasi --output-on-failure
```

The binary is `bgdc.wasm`. This build is compiler-only: zlib + bundled DES, no SDL, no `bgdi`.

Run it with [Wasmtime](https://wasmtime.dev/). `--dir=.` preopens the current directory so the module can read `.prg` files and write the `.dcb`. Paths must stay under a preopened directory (a host `/tmp` is not visible unless you also pass `--dir=/tmp`):

```shell
wasmtime --dir=. ./dist/wasi-wasm32-static/bgdc.wasm -- -o platforms/web/demo/hello.dcb platforms/web/demo/hello.prg
```

You can also pass an existing toolchain without `BENNUGD_WASI`:

```shell
cmake -B build-wasi \
  -DCMAKE_TOOLCHAIN_FILE="$WASI_SDK_PATH/share/cmake/wasi-sdk-p1.cmake" \
  -DUSE_LIBDES=ON
```

### Emscripten interpreter (`bgdi`)

Needs Docker. `docker/Dockerfile.wasm` extends [`emscripten/emsdk`](https://hub.docker.com/r/emscripten/emsdk) with ninja (native `bgdc` is compiler-only; `emcmake` builds `bgdi`):

```shell
bash scripts/build.sh wasm
python3 -m http.server 8080 --directory dist/web-wasm32-static
```

Open `http://localhost:8080/`. Drop a `.dcb` plus assets (or a game folder) onto the page to run it. Every `platforms/web/demo/*.dcb` is preloaded and listed as a bundled demo. Asyncify lets `SDL_Delay` yield to the browser.

Pushes to `main` run CI, then `.github/workflows/pages.yml` publishes the `web-wasm32-static` artifact as the site root and Doxygen API docs under `/docs/` (see `doc/pages.yml`). In the repo set **Settings → Pages → Source** to **GitHub Actions**.

Generate API docs locally (Docker image `bennugd64-doxygen`, or local `doxygen` if installed):

```shell
bash doc/generate.sh
# open doc/html/index.html
```

Force the container (same image as GitHub Pages):

```shell
USE_DOCKER=1 bash doc/generate.sh
```

## Android

Needs Docker. `docker/Dockerfile.android` is a toolchain image (JDK 17, Android SDK/NDK, CMake, Ninja, Gradle) built for **linux/amd64** (the NDK host tools are x86_64; on Apple Silicon Docker uses qemu). It does not clone this repo or bake Bennu into the image.

```shell
bash scripts/build.sh android
```

That configures native `bgdc` (`android-host`), compiles `platforms/web/demo/*.prg`, cross-compiles `libmain.so` with the NDK (`android-arm64`, API 28, arm64-v8a), copies SDL3 Java from FetchContent, and runs Gradle to produce `dist/android-arm64-static/bennugd64.apk`.

Install the debug APK on an arm64 device or emulator (Android 9+). The APK ships `hello.dcb` as `assets/main.dcb`. On first launch it is copied to app-specific external storage (`/sdcard/Android/data/org.bennugd.player/files/main.dcb`) only if that file is missing. To ship your own game, replace `assets/main.dcb` (and any extra files) in a copy of `platforms/android/`, or drop `main.dcb` and assets into that `files/` directory after install:

```shell
adb push platforms/web/demo/fire.dcb /sdcard/Android/data/org.bennugd.player/files/main.dcb
```

SDL3 is a shared `libSDL3.so` because `SDLActivity` loads it next to `libmain.so`. Modules are linked into `libmain.so`.

## Nintendo Switch

Needs Docker. `docker/Dockerfile.switch` is a toolchain image (`devkitpro/devkita64` plus host gcc, CMake, Ninja) built for **linux/amd64** (devkitA64 host tools are x86_64; on Apple Silicon Docker uses qemu). It does not clone this repo or bake Bennu into the image.

```shell
bash scripts/build.sh switch
```

That configures native `bgdc` (`switch-host`), compiles `platforms/web/demo/*.prg`, cross-compiles `bgdi.elf` with libnx (`switch-aarch64`), and runs `nacptool` / `elf2nro` to produce `dist/switch-aarch64-static/bennugd64.nro`. The NRO RomFS ships `hello.dcb` as `main.dcb`. Copy the `.nro` to `sdmc:/switch/` on a homebrew Switch, or send it with `nxlink`. A `main.dcb` in `sdmc:/switch/bennugd64/` (the Ryujinx SD card included) is loaded instead of the RomFS game; other files in that folder are searched first. Delete that `main.dcb` to run the bundled demo again. The NRO also ships `key2joy.cfg`. A copy in `sdmc:/switch/bennugd64/key2joy.cfg` replaces it. The release zip includes `repack.py` to replace that RomFS. Face names follow position: cross is B, circle is A, square is Y, triangle is X, Plus is Enter, Minus is Escape.

SDL3 comes from the [devkitPro SDL `switch-sdl-3.4`](https://github.com/devkitPro/SDL/tree/switch-sdl-3.4) branch (homebrew video/audio). Modules are linked into `bgdi.elf`.

## Sega Dreamcast

Needs Docker. `docker/Dockerfile.dreamcast` is a toolchain image built for **linux/amd64** (SH4 host tools are x86_64; on Apple Silicon Docker uses qemu). It does not clone this repo or bake Bennu into the image.

The toolchain image is [`kallistios/dc-kos-toolchain`](https://hub.docker.com/r/kallistios/dc-kos-toolchain) (KallistiOS, `sh-elf` GCC 14, CMake, Ninja, `mkdcdisc`). `mkdcdisc` writes IP.BIN; the old `nold360/kallistios-sdk` Hub image is not used (Buildx cannot COPY layers from that 2021 image).

```shell
bash scripts/build.sh dreamcast
```

That configures native `bgdc` (`dreamcast-host`), compiles `platforms/web/demo/*.prg`, cross-compiles `bgdi.elf` with KallistiOS (`dreamcast-sh4`), and runs `mkdcdisc` to produce `dist/dreamcast-sh4-static/bennugd64.cdi`. The ISO ships `hello.dcb` as `main.dcb` (loaded from `/cd/`). Burn or emulate the `.cdi`, or send `bgdi.elf` with `dc-tool`. Extra files can go on the ISO next to `main.dcb`.

SDL3 comes from the [GPF SDL `dreamcastSDL3`](https://github.com/GPF/SDL/tree/dreamcastSDL3) branch (KallistiOS video/audio). Modules are linked into `bgdi.elf`.

## PlayStation Portable

Needs Docker. `docker/Dockerfile.psp` is a toolchain image built for **linux/amd64** (psp-gcc host tools are x86_64; on Apple Silicon Docker uses qemu). It does not clone this repo or bake Bennu into the image.

The toolchain image is [`pspdev/pspdev`](https://hub.docker.com/r/pspdev/pspdev) (`psp-gcc` GCC 15, pspsdk, CMake, packaged SDL3, `pack-pbp` / `mksfoex`). Host gcc and Ninja are installed for native `bgdc`.

```shell
bash scripts/build.sh psp
```

That configures native `bgdc` (`psp-host`), compiles `platforms/web/demo/*.prg`, cross-compiles `bgdi.elf` with pspdev (`psp-mips`), and runs `pack-pbp` to produce `dist/psp-mips-static/EBOOT.PBP`. The game folder ships `hello.dcb` as `main.dcb`. Copy the folder to `ms0:/PSP/GAME/bennugd64/` on a homebrew PSP (or open `EBOOT.PBP` in PPSSPP). Put your game's `main.dcb` next to `EBOOT.PBP`.

For **Streets of Rage Remake**, copy the **entire** SoRR install folder (not just the DCB): `mod/`, `palettes/`, etc., plus `SorR.dat` or `main.dcb` beside `EBOOT.PBP`. In `mod/system.txt`, set the first line after the comments to `PSP` (not `PC`) so menus and controls match handheld ports. SoRR is a large game (~300 MB DCB); it may run in PPSSPP on a PC but can run out of memory on real PSP hardware.

SDL3 and SDL3_mixer come from the pspdev packages (Allegrex GU/audio). Modules are linked into `bgdi.elf`.

## PlayStation Vita

Needs Docker. `docker/Dockerfile.vita` is a toolchain image from [`vitasdk/vitasdk`](https://hub.docker.com/r/vitasdk/vitasdk) (Ubuntu 24.04, `arm-vita-eabi-gcc`, `vita-elf-create` / `vita-make-fself` / `vita-pack-vpk`). Host gcc and Ninja are installed for native `bgdc`. The image is linux/amd64 and linux/arm64.

```shell
bash scripts/build.sh vita
```

That configures native `bgdc` (`vita-host`), compiles `platforms/web/demo/*.prg`, cross-compiles `bgdi` with vitasdk (`vita-arm`), and packs `dist/vita-arm-static/bennugd64.vpk` (title id `BGDV00001`). Install the VPK on a jailbroken Vita.

**Where `main.dcb` goes** (first match wins):

1. `ux0:/data/bennugd64/main.dcb` — drop-in game (create the folder in VitaShell; name must be `main.dcb`)
2. `app0:/main.dcb` — bundled in the VPK (`hello.dcb` from `platforms/web/demo/hello.prg`)
3. `app0:/` cwd as `main.dcb`

Other assets (FPG, WAV, palettes, …) also go in `ux0:/data/bennugd64/` or next to the DCB in the VPK. Compile with the matching `vita-host` `bgdc`, not a random desktop Bennu.

On **real hardware**, relative `fopen` does not follow POSIX cwd the way Vita3K does. The interpreter prefixes asset opens with the directory that held `main.dcb` (`ux0:/data/bennugd64/` or `app0:/`) so both the emulator and a device see the same files.

For **Streets of Rage Remake**, copy the **entire** install into `ux0:/data/bennugd64/` (not only the DCB): `palettes/`, `mod/`, maps, and so on, plus `main.dcb` (rename `SorR.dat` if needed). In `mod/system.txt`, handheld ports use `PSP`. The interpreter keeps SoRR's 16-bit buffer (GXM uploads RGB565), turns vsync off, and sets ARM/bus/GPU to 444/222/222; Vita3K will still look smooth, the device no longer software-scales to 960x544.

If none of those files exist, the screen lists the paths (same idea as the PS2 missing-DCB help). CROSS / START / SELECT quits. LiveArea has no console; copy `ux0:/data/bennugd64/bgdi.log` after a silent close. SELECT is Escape (hello's `key(_esc)`); START is Enter.

Crashes write `ux0:/data/psp2core-*-eboot.bin.psp2dmp` (gzip ELF core). Copy it off the Vita and:

```shell
python3 scripts/vita/parse-dmp.py ~/psp2core-….psp2dmp dist/vita-arm-static/bgdi.elf
```

Use the unstripped `bgdi.elf` from the same build, not `eboot.bin`. For disassembly around PC: [vita-parse-core](https://github.com/xyzz/vita-parse-core) (`python2 main.py dump.psp2dmp bgdi.elf`) with `arm-vita-eabi-addr2line` on `PATH`.

SDL3 is FetchContent (official Vita GXM backend). Modules are linked into `bgdi`.

## Apple tvOS

Needs **Docker** (osxcross + an iPhoneOS.sdk retargeted at tvOS). The interpreter is a flat unsigned `bgdi.app`; compile `.prg` in the image with `tvos-host` `bgdc`.

```shell
bash scripts/build.sh tvos
```

That configures Linux `bgdc` (`tvos-host`), compiles `platforms/web/demo/*.prg`, copies `hello.dcb` to `platforms/tvos/contents/main.dcb`, and builds `bgdi.app` (`tvos-arm64`) into `dist/tvos-arm64-static/`. Sign on a Mac before installing on an Apple TV (`codesign` / Xcode). **Do not install this `.app` in Simulator** — it is `appletvos`, so SpringBoard opens it and the process dies at once.

For the tvOS Simulator:

```shell
bash scripts/build.sh tvos simulator
```

That uses osxcross (`tvos-simulator-arm64`) in the same Docker image and installs `dist/tvos-simulator-arm64-static/bgdi.app`. On a Mac, `scripts/build.sh tvos simulator` still uses the Xcode `tvos-simulator` preset. Optional: `BENNUGD_BUNDLE_IDENTIFIER` (default `org.bennugd64.player`) and `BENNUGD_BUNDLE_NAME` (default `BennuGD64`).

A GitHub Simulator zip (or a Finder unzip of a Linux zip) drops the execute bit and has no ad-hoc signature, so SpringBoard opens `bgdi.app` and the process dies at once. On a Mac, from the extracted folder:

```shell
bash sim-install.sh
```

That runs `chmod +x`, `codesign --sign -`, and `xcrun simctl install booted` if a Simulator is already booted.

**Where `main.dcb` goes:** files in `platforms/tvos/contents/` are copied to the `.app` root (flat bundle, same as PixTudio). `bgdi` looks for `main.dcb` in Documents (`SDL_GetPrefPath("bennugd64", "bgdi")`) first, then next to the executable via `SDL_GetBasePath()`. Put the **entire** game tree next to the DCB (not only `main.dcb`). Relative paths are resolved against that directory; absolute paths are unchanged. Compile with the matching `tvos-host` `bgdc`, not a random desktop Bennu.

Siri Remote / Game Controller: D-pad is arrows, click/A is Space, Play/Pause is Enter, Menu/B is Escape. Phantom SDL Escape is cleared so `hello.prg` does not exit immediately.

SDL3 is FetchContent (Metal). Modules are linked into `bgdi.app`. Deployment target is tvOS 15.0. The image skips `actool` (no App Icon catalog).

On a Mac with Xcode, `cmake --preset tvos-simulator` still builds a Simulator `.app` with the Xcode generator (not Docker).

## Apple iOS

Needs **Docker** (osxcross + iPhoneOS.sdk). The interpreter is a flat unsigned `bgdi.app`; compile `.prg` in the image with `ios-host` `bgdc`.

```shell
bash scripts/build.sh ios
```

That configures Linux `bgdc` (`ios-host`), compiles `platforms/web/demo/*.prg`, copies `hello.dcb` to `platforms/ios/contents/main.dcb`, and builds `bgdi.app` (`ios-arm64`) into `dist/ios-arm64-static/`. Sign on a Mac before installing on a device (`codesign` / Xcode). **Do not install this `.app` in Simulator** — it is `iphoneos`.

For the iOS Simulator:

```shell
bash scripts/build.sh ios simulator
```

That uses osxcross (`ios-simulator-arm64`) in the same Docker image and installs `dist/ios-simulator-arm64-static/bgdi.app`. On a Mac, `scripts/build.sh ios simulator` still uses the Xcode `ios-simulator` preset. Optional: `BENNUGD_BUNDLE_IDENTIFIER` (default `org.bennugd64.player`) and `BENNUGD_BUNDLE_NAME` (default `BennuGD64`).

Same as tvOS: unzip on a Mac and run `bash sim-install.sh` from the extracted folder (or `bash scripts/apple/sim-install.sh /path/to/bgdi.app`). Do not install the **device** zip in Simulator.

**Where `main.dcb` goes:** files in `platforms/ios/contents/` are copied to the `.app` root. `bgdi` looks for `main.dcb` in Documents (`SDL_GetPrefPath("bennugd64", "bgdi")`) first, then next to the executable via `SDL_GetBasePath()`. Put the **entire** game tree next to the DCB. Relative paths are resolved against that directory; absolute paths are unchanged. Finder file sharing is on (`UIFileSharingEnabled`), so you can drop a DCB plus its asset folders into the app's Documents folder. Compile with the matching `ios-host` `bgdc`, not a random desktop Bennu.

Gamepad / touch: D-pad and left-side stick are arrows, A / right-lower tap is Space, Start / right-upper tap is Enter, B is Escape. The system Home / Guide button is not mapped. Phantom SDL Escape is cleared so `hello.prg` does not exit immediately. Landscape only.

SDL3 is FetchContent (Metal). Modules are linked into `bgdi.app`. Deployment target is iOS 17.0. The image skips `actool` (no App Icon catalog).

On a Mac with Xcode, `cmake --preset ios-simulator` still builds a Simulator `.app` with the Xcode generator (not Docker).

## PlayStation 2

Needs Docker. `docker/Dockerfile.ps2` is a toolchain image built for **linux/amd64** (Emotion Engine host tools are x86_64; on Apple Silicon Docker uses qemu). It does not clone this repo or bake Bennu into the image.

The toolchain image is [`ps2dev/ps2dev`](https://hub.docker.com/r/ps2dev/ps2dev) (`mips64r5900el-ps2-elf-gcc`, ps2sdk, gsKit, `bin2c`). Host gcc and Ninja are installed for native `bgdc`. USB `usbd.irx` / `usbhdfsd.irx` are embedded like the historical BennuGD PS2 port.

```shell
bash scripts/build.sh ps2
```

That configures native `bgdc` (`ps2-host`), compiles `platforms/web/demo/*.prg`, cross-compiles `bgdi.elf` with ps2dev (`ps2-mips`), and stages `dist/ps2-mips-static/` (`bgdi.elf`, `main.dcb`, `SYSTEM.CNF`, `bennugd64.iso`).

**Where `main.dcb` goes:** always in the **same folder as `bgdi.elf`**. The Docker build already copies `hello.dcb` there as `main.dcb`. The ISO has the same files as ISO 9660 `MAIN.DCB` / `BGDI.ELF`.

PCSX2 (ISO / cdrom):

1. **File → Open** `dist/ps2-mips-static/bennugd64.iso` (or put the ISO in the disc tray and boot it).
2. The interpreter keeps CDVD mounted (no IOP reset), loads `cdfs:` and reads `cdrom0:\MAIN.DCB;1`.

PCSX2 (Host Filesystem — no USB image needed):

1. Leave `bgdi.elf` and `main.dcb` together in `dist/ps2-mips-static/` (do not open a copy of the ELF from another directory).
2. **Settings → Emulation → Enable Host Filesystem.** The interpreter keeps `host:` mounted (no IOP reset) and loads `host:main.dcb`. Without HostFS, `host:` is empty and you get a message asking for `main.dcb`.
3. **File → Open** `bgdi.elf` (not the ISO).

uLaunchELF on USB: copy the whole folder to the stick and run `bgdi.elf`; that path resets IOP and looks for `mass:/MAIN.DCB`. Put your game's `main.dcb` next to the ELF.

SDL3 is the official PS2 gsKit backend (FetchContent). zlib and libpng come from ps2sdk-ports so they match the headers already on the EE include path. Modules are linked into `bgdi.elf`.

## PlayStation 3

Needs Docker. `docker/Dockerfile.ps3` is a toolchain image built for **linux/amd64** (PPU host tools are x86_64; on Apple Silicon Docker uses qemu). It does not clone this repo or bake Bennu into the image.

The image copies [`hldtux/ps3dev`](https://hub.docker.com/r/hldtux/ps3dev) (`powerpc64-ps3-elf-gcc` / `ppu-gcc`, PSL1GHT, `sprxlinker`, `make_self_npdrm`, `sfo.py`, `pkg.py`) onto Ubuntu 24.04. Host gcc and Ninja are installed for native `bgdc`.

```shell
bash scripts/build.sh ps3
```

That configures native `bgdc` (`ps3-host`), compiles `platforms/web/demo/*.prg`, cross-compiles `bgdi.elf` with PSL1GHT (`ps3-ppu`), then packs `dist/ps3-ppu-static/bennugd64.pkg` (title id `BGD300001`, content id `UP0000-BGD300001_00-0000000000000000`). Install the PKG on a CFW PS3 (Package Manager / MMCM).

**Where `main.dcb` goes** (first match wins):

1. `/dev_usb000/bennugd64/main.dcb` — USB drop-in
2. `/dev_hdd0/tmp/bennugd64/main.dcb`
3. `/dev_hdd0/game/BGD300001/USRDIR/main.dcb` — bundled in the PKG (`hello.dcb` from `platforms/web/demo/hello.prg`)
4. `/app_home/main.dcb` — ps3load / debugger
5. cwd as `main.dcb`

Other assets (FPG, WAV, …) also go in those search paths. Compile with the matching `ps3-host` `bgdc`, not a random desktop Bennu.

If none of those files exist, the screen lists the paths. CROSS / START / SELECT quits. XMB has no console; copy `/dev_hdd0/tmp/bennugd64/bgdi.log` after a silent close. SELECT is Escape (hello's `key(_esc)`); START is Enter.

SDL3 comes from the [onesixromcom/SDL](https://github.com/onesixromcom/SDL) `ps3` branch (PSL1GHT RSX). Modules are linked into `bgdi.elf`.

## PlayStation 4

Needs Docker. `docker/Dockerfile.ps4` is a toolchain image built for **linux/amd64** (OpenOrbis host tools are x86_64; on Apple Silicon Docker uses qemu). It does not clone this repo or bake Bennu into the image.

The image unpacks [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) (`OO_PS4_TOOLCHAIN`, `create-fself`, `PkgTool.Core`, `create-gp4`) onto Ubuntu 24.04 with clang/lld. Host gcc and Ninja are installed for native `bgdc`.

```shell
bash scripts/build.sh ps4
```

That configures native `bgdc` (`ps4-host`), compiles `platforms/web/demo/*.prg`, cross-compiles `bgdi.elf` with OpenOrbis (`ps4-x86_64`), then packs `dist/ps4-x86_64-static/bennugd64.pkg` (title id `BGDG00001`, content id `IV0000-BGDG00001_00-BENNUGD640000000`). Install the PKG on a jailbroken PS4.

**Where `main.dcb` goes** (first match wins):

1. `/mnt/usb0/bennugd64/main.dcb` — USB drop-in
2. `/data/bennugd64/main.dcb`
3. `/app0/main.dcb` — bundled in the PKG (`hello.dcb` from `platforms/web/demo/hello.prg`)
4. cwd as `main.dcb`

Other assets (FPG, WAV, …) also go in those search paths. Compile with the matching `ps4-host` `bgdc`, not a random desktop Bennu.

If none exists, a fallback pattern is displayed. CROSS / OPTIONS quits. Copy
`/data/bennugd64/bgdi.log` after a silent close. OPTIONS is Enter; touch pad is
Escape. The log captures stdout/stderr from startup and records common fatal
signals before the process exits, when the OpenOrbis signal layer receives
them.

Official SDL3 for PS4 is NDA-only and OpenOrbis ships SDL2. Bennu therefore
keeps upstream SDL3 for software surfaces, codecs and mixing, while its
PS4 layer talks directly to the public OpenOrbis APIs:

- `sceVideoOut`: double-buffered 1920×1080 software presentation;
- `sceAudioOut`: F32 stereo at 48 kHz, fed by `MIX_Generate`;
- `scePad`: DualShock keys and `JOY_*` axes/buttons/hats.
- `libkernel`: frame timing, without SDL's Linux event/timer paths.

The PS4 port does not create an `SDL_Window`, pump SDL events or use SDL's
software renderer. Bennu draws into SDL surfaces and the platform presenter
copies each completed frame directly to VideoOut.

The package must contain `sce_module/libc.prx` and
`sce_module/libSceFios2.prx`; `scripts/build.sh` now stops instead of producing
an incomplete PKG when either file is unavailable. `scripts/build.sh ps4`
produces only the production `bennugd64.pkg`. The icon is generated by Bennu's
packaging step and is not copied from an OpenOrbis sample.

## PlayStation 5

Needs Docker. `docker/Dockerfile.ps5` installs [ps5-payload-sdk](https://github.com/ps5-payload-dev/sdk) and the native application tools from [ProsperoStore](https://github.com/darkxex/ProsperoStore/tree/22d5a44a053b4dad4f3a5867fe39d262a80a1b8c/tooling/native).

```shell
bash scripts/build.sh ps5
```

The build compiles the demos with host `bgdc` and writes these files to `dist/ps5-x86_64-static/`:

- `bennugd64-ps5-title.zip` contains the `PPSA64001` native title folder.
- `bgdi.elf` is the standalone payload interpreter for an ELF loader.

The title folder runs on firmware **13.60** after **kstuff 1.13** and then **ShadowMountPlus**. ShadowMountPlus scans `/data/homebrew/` (internal) and `/mnt/usb0/homebrew/` through `/mnt/usb7/homebrew/` (USB). Extract the zip so the title id is the folder name, with no extra directory around it:

```text
/data/homebrew/PPSA64001/
├── eboot.bin
├── sce_sys/
│   ├── icon0.png
│   └── param.json
├── sce_module/
│   ├── libc.prx
│   └── libc.prx.LICENSE.txt
└── data/
    └── main.dcb
```

`eboot.bin` and `libc.prx` must stay executable (`755`). A copy that drops those bits will not start.

`/app0` is the running eboot's own folder. It does not appear in the file manager; that view shows `/data` and `/mnt`. The native title opens the first `main.dcb` it finds: `/mnt/usb0/bennugd64/`, `/mnt/ext0/bennugd64/`, `/mnt/ext1/bennugd64/`, `/data/bennugd64/`, `/user/homebrew/bennugd64/`, then `PPSA64001/data/main.dcb` under `/mnt/ext1/homebrew/`, `/mnt/ext0/homebrew/`, `/data/homebrew/` and `/mnt/usb0/homebrew/`, then `/app0/data/main.dcb` and `/app0/main.dcb`. To ship a different game, compile it with the matching `ps5-host` `bgdc` and replace that `main.dcb`. Put the game's assets in the same directory.

**Standalone payload `main.dcb` search order** (first match wins):

1. `/mnt/usb0/bennugd64/main.dcb`
2. `/data/bennugd64/main.dcb`
3. `/user/homebrew/bennugd64/main.dcb`
4. `/app0/main.dcb`
5. `main.dcb` in the loader's working directory

Other assets (FPG, WAV, …) also go in those search paths. Compile with the matching `ps5-host` `bgdc`.

If no DCB is found, the interpreter displays a fallback pattern. CROSS or OPTIONS quits the fallback screen. For a silent close, look for `/data/bennugd64/bgdi.log` or, for the native title, `/download0/bgdi.log`. The native title also emits an early marker to the PS5 kernel log. During gameplay, OPTIONS is Enter and the touch pad is Escape.

Upstream SDL3 has no Prospero video driver. Bennu keeps it for software surfaces and mixing, and talks to the payload SDK directly:

- `sceVideoOut`: double-buffered 1080p (or 4K when the output reports it);
- `scePad`: DualSense keys and `JOY_*` axes/buttons/hats;
- `sceAudioOut`: stereo audio at 48 kHz from SDL_mixer.

The port does not create an `SDL_Window`. Bennu draws into SDL surfaces and the presenter copies each frame to VideoOut.

## OpenPandora


Needs Docker. `docker/Dockerfile.pandora` is a toolchain image built for **linux/amd64** (Ångström host tools are x86_64; on Apple Silicon Docker uses qemu). It does not clone this repo or bake Bennu into the image.

The toolchain image is [`scummvm/dockerized-toolchains:openpandora`](https://hub.docker.com/r/scummvm/dockerized-toolchains) (`arm-angstrom-linux-gnueabi` GCC 8.3, glibc 2.9 sysroot, CMake, Ninja).

```shell
bash scripts/build.sh pandora
```

That configures native `bgdc` (`pandora-host`), compiles `platforms/web/demo/*.prg`, cross-compiles `bgdi` for Cortex-A8 (`pandora-arm`), and runs `mksquashfs` to produce `dist/pandora-arm-static/bennugd64.pnd`. The PND ships `hello.dcb` as `main.dcb`. Copy the `.pnd` to the Pandora SD card, or run `./bgdi` next to `main.dcb`. Extra files can go in the PND next to `main.dcb`.

SDL3 is the official Linux X11 software backend (the Ångström sysroot has no GLES). Modules are linked into `bgdi`.

## Zeebo

Needs Docker. `docker/Dockerfile.zeebo` starts from [`hldtux/zeebo-sdk`](https://hub.docker.com/r/hldtux/zeebo-sdk), published from [humbertodias/docker-brew-sdk](https://github.com/humbertodias/docker-brew-sdk). That image provides a little-endian ARM11 compiler (`arm-none-eabi`, soft-float, newlib) and Wine/`elf2mod` for **linux/amd64**. Later runs reuse `bennugd64-zeebo`. It does not clone this repo or bake Bennu into the image.

```shell
bash scripts/build.sh zeebo
```

That configures native `bgdc` (`zeebo-host`), compiles `platforms/web/demo/*.prg`, and cross-compiles `bgdi.elf` (`zeebo-arm`) into `dist/zeebo-arm-static/`. The ELF is ARMv6, ARM state, soft-float, little-endian, and exports `AEEMod_Load`. The image includes Qualcomm `elf2mod.exe` and 32-bit Wine. The same command writes the SD card layout:

```text
mif/bgdi.mif
mod/bgdi/bgdi.mod
mod/bgdi/main.dcb
mod/bgdi/udata/
```

Copy `mif/` and `mod/` to the root of the SD card. The `.mif` names the applet BennuGD64 (class `0x0100B6D1`) and comes from `platforms/zeebo/bgdi.brx`. Put this console's test signature at `mod/bgdi/bgdi.sig`. That signature is issued for the handset IMEI, so the build does not create it. `elf2mod` comes from the image. Set `ZEEBO_TOOLSET` only to mount a different copy over `/opt/brew-toolset`.

SDL3 uses the dummy video driver and a software renderer at the console's VGA size, 640×480. There is no hardware FPU.

## Nintendo Wii

Needs Docker. `docker/Dockerfile.wii` is a toolchain image (`devkitpro/devkitppc` plus host gcc, CMake, Ninja) built for **linux/amd64** (devkitPPC host tools are x86_64; on Apple Silicon Docker uses qemu). It does not clone this repo or bake Bennu into the image.

```shell
bash scripts/build.sh wii
```

That configures native `bgdc` (`wii-host`), compiles `platforms/web/demo/*.prg`, cross-compiles `bgdi.elf` with libogc (`wii-powerpc`), and runs `elf2dol` to produce `dist/wii-powerpc-static/apps/bennugd64/boot.dol`. The folder ships `hello.dcb` as `main.dcb`. Copy `apps/bennugd64/` to a real SD card and launch from the Homebrew Channel. Put your game's `main.dcb` next to `boot.dol`.

In Dolphin, **File → Open** `dist/wii-powerpc-static/bgdi.elf` (not the game list, and not `boot.dol` from the SD). Opening a DOL/ELF that lives **on** the virtual SD is a black screen; the interpreter must stay on the host disk, and `main.dcb` must be on the SD image. Do **not** point **SD Card Path** at a folder — that path is the `.raw` file, and using a directory makes Dolphin report **Failed to init core**. Use **Options → Configuration → Wii**:

1. Leave **SD Card Path** as the default `WiiSD.raw` (macOS: `~/Library/Application Support/Dolphin/Load/WiiSD.raw`).
2. Enable **Insert SD Card**.
3. Set **SD Sync Folder** to Dolphin's `Load/WiiSDSync` (macOS: `~/Library/Application Support/Dolphin/Load/WiiSDSync`). Put `main.dcb` in that folder root (`sd:/main.dcb`). Do not put `bgdi.elf` or `boot.dol` there.
4. Click **Convert Folder to File Now**. Leave **Automatically Sync with Folder** off while you run — converting an empty folder wipes the SD image.
5. **File → Open** `dist/wii-powerpc-static/bgdi.elf`.

The interpreter reads `sd:/main.dcb` from **`WiiSD.raw`**, not from `WiiSDSync` and not from `dist/`. The sync folder is only a staging area. Files move into the image when you click **Convert Folder to File Now** (or when automatic sync is on). Deleting `WiiSDSync` does not empty the `.raw`.

### Update only the DCB

Compile on the host (`bgdc -o main.dcb game.prg`). Then either:

**Mount the image** (replaces one file, leaves the rest of the card). Quit Dolphin first.

macOS:

```shell
hdiutil attach -imagekey diskimage-class=CRawDiskImage ~/Library/Application\ Support/Dolphin/Load/WiiSD.raw
```

The volume appears in Finder (often named **NO NAME**). Replace `main.dcb` at the root, then eject before opening Dolphin again:

```shell
hdiutil detach "/Volumes/NO NAME"
```

If attach reports *no mountable file systems*:

```shell
hdiutil mount "$(hdiutil attach -nomount -imagekey diskimage-class=CRawDiskImage ~/Library/Application\ Support/Dolphin/Load/WiiSD.raw)"
```

**Or use Convert:** **Convert File to Folder Now** (extracts `WiiSD.raw` into `WiiSDSync/`), replace `WiiSDSync/main.dcb`, then **Convert Folder to File Now**. Do not convert from an empty folder.

For **Streets of Rage Remake**, copy the **entire** install onto the SD image root (not only the DCB): `palettes/`, `mod/`, maps, and so on, plus `SorR.dat` or `main.dcb`. The interpreter adds those subfolders to the file PATH (SoRR loads `galsia.pal` by basename). In `mod/system.txt`, handheld ports use `PSP`; on Wii try `PC` if menus look wrong.

SDL3 comes from the [lucaspcamargo/SDL3-libogc2](https://github.com/lucaspcamargo/SDL3-libogc2) `fixes` branch (GX video / AESND audio). Modules are linked into `bgdi.elf`.

## CI/CD

GitHub Actions (`.github/workflows/ci.yml`):

- Docker platforms share one `build` job keyed by `matrix.platform` (`linux`, `windows`, `macos`/osxcross, `wasm`, `android`, `switch`, `dreamcast`, `psp`, `vita`, `ps2`, `ps3`, `ps4`, `pandora`, `zeebo`, `wii`, `tvos`, `ios`): `docker/Dockerfile.$platform` then `scripts/build.sh`. Linux, Windows, and osxcross (x86_64 and arm64) also build shared modules. Pages deploys the `web-wasm32-static` artifact.
- WASI — host `cmake --preset wasi` + CTest (Wasmtime) → `bennugd64-<tag>-wasi-wasm32-static.zip`

On any git tag (for example `1.2.3`), that tag is the version in the `bgdc`/`bgdi` banners, `BUILD_INFO.txt`, and archive names (`bennugd64-<tag>-<os>-<arch>-static` or `-shared`; wasm zips for `web-wasm32-static` and `wasi-wasm32-static`; Android zip for `android-arm64-static`; Switch zip for `switch-aarch64-static`; Dreamcast zip for `dreamcast-sh4-static`; PSP zip for `psp-mips-static`; Vita zip for `vita-arm-static`; tvOS zips for `tvos-arm64-static` and `tvos-simulator-arm64-static`; iOS zips for `ios-arm64-static` and `ios-simulator-arm64-static`; PS2 zip for `ps2-mips-static`; PS3 zip for `ps3-ppu-static`; PS4 zip for `ps4-x86_64-static`; Pandora zip for `pandora-arm-static`; Zeebo zip for `zeebo-arm-static`; Wii zip for `wii-powerpc-static`). The workflow publishes a GitHub Release with archives that embed zlib, libpng, SDL3, SDL3_mixer and the bundled DES library statically (WASI archives embed only zlib and DES; the Android APK ships shared `libSDL3.so` + `libmain.so`; the Switch NRO links SDL3 statically from the devkitPro fork; the Dreamcast CDI links SDL3 statically from the GPF Dreamcast fork; the PSP PBP links SDL3 statically from the pspdev packages; the Vita VPK links official SDL3 statically from FetchContent; the tvOS `.app` links official SDL3 statically with Metal; the iOS `.app` links official SDL3 statically with Metal; the PS2 ISO links official SDL3 statically from FetchContent; the PS3 PKG links SDL3 statically from the onesixromcom PSL1GHT fork; the Pandora PND links official SDL3 statically against the Ångström sysroot; the Wii DOL links SDL3 statically from the libogc2 fork). OS graphics/audio libraries may still be required at runtime on native builds.
