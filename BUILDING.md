# Building BennuGD64

## Layout

| Path | Role |
|------|------|
| `core/`, `modules/`, `3rdparty/` | Engine sources |
| `ports/<port>/` | Toolchain image and CI variants (`ci.json`) |
| `ports/<port>/cmake/` | Platform options, cross toolchain files, and package recipes |
| `ports/<port>/scripts/` | Setup needed by specific SDKs |
| `ports/<port>/assets/`, `packaging/`, `src/` | Port-specific assets, packaging projects, and compatibility sources |
| `ports/shared/` | Common recipes, Apple SDK helpers, and sample games |
| `CMakePresets.json` | Native and cross-build presets for the supported CMake versions |
| `scripts/build.sh` | Bash entry point for the CMake launcher |
| `ports/shared/cmake/Launcher.cmake` | Build command dispatch and execution order |
| `ports/shared/cmake/DockerConfig.cmake` | Docker image settings and image build arguments |
| `ports/shared/cmake/DockerCommand.cmake` | Docker commands for images, shells, and builds |
| `ports/shared/cmake/DockerPackage.cmake` | Package build commands and SDK settings |
| `ports/shared/cmake/PrefetchSources.cmake` | FetchContent source reuse and prefetch |
| `ports/shared/cmake/BuildConfig.cmake` | Preset selection and build and install directories |

## Docker

Run the launcher from the repository root with Bash, CMake 3.19 or later, and [Docker](https://www.docker.com/get-started/). The host CMake resolves the Docker settings and reads build and install paths from `CMakePresets.json`. With a local toolchain or an SDK already configured, use the [CMake presets](#native-cmake) directly.

```shell
bash scripts/build.sh switch
bash scripts/build.sh windows shared
bash scripts/build.sh macos arm64 libretro
bash scripts/build.sh ios simulator
bash scripts/build.sh android image
bash scripts/build.sh android shell
```

Pass the arguments in the first column to `bash scripts/build.sh`.

Use `bash scripts/build.sh --build-config <port> [variant] [linkage]` to print
the selected preset and its `binaryDir` and `installDir` from `CMakePresets.json` without starting Docker.

| Command | Port guide | Output |
|---------|-------|--------|
| `linux` / `linux shared` / `linux libretro` | [Linux](ports/linux/README.md) | `dist/linux-{static,shared,libretro}/` |
| `wasm` / `wasm libretro` | [Emscripten](ports/wasm/README.md) | `dist/web-wasm32-static/` or `dist/web-wasm32-libretro/` |
| `android` / `android libretro` | [Android](ports/android/README.md) | `dist/android-arm64-static/` (`bennugd64.apk`) or `dist/android-arm64-libretro/` |
| `switch` / `switch libretro` | [Nintendo Switch](ports/switch/README.md) | `dist/switch-aarch64-static/` (`bennugd64.nro`) or `dist/switch-aarch64-libretro/` |
| `dreamcast` | [Sega Dreamcast](ports/dreamcast/README.md) | `dist/dreamcast-sh4-static/` (`bennugd64.cdi`) |
| `psp` | [PlayStation Portable](ports/psp/README.md) | `dist/psp-mips-static/` (`EBOOT.PBP`) |
| `vita` | [PlayStation Vita](ports/vita/README.md) | `dist/vita-arm-static/` (`bennugd64.vpk`) |
| `tvos` / `tvos device` | [Apple tvOS](ports/tvos/README.md) | `dist/tvos-arm64-static/` (`bgdi.app`, unsigned **device**, osxcross) |
| `tvos simulator` | [Apple tvOS](ports/tvos/README.md) | `dist/tvos-simulator-arm64-static/` (`bgdi.app` for Simulator, osxcross; Xcode on a Mac still works) |
| `ios` / `ios device` | [Apple iOS](ports/ios/README.md) | `dist/ios-arm64-static/` (`bgdi.app`, unsigned **device**, osxcross) |
| `ios simulator` | [Apple iOS](ports/ios/README.md) | `dist/ios-simulator-arm64-static/` (`bgdi.app` for Simulator, osxcross; Xcode on a Mac still works) |
| `ps2` | [PlayStation 2](ports/ps2/README.md) | `dist/ps2-mips-static/` (`bgdi.elf`, `bennugd64.iso`) |
| `ps3` | [PlayStation 3](ports/ps3/README.md) | `dist/ps3-ppu-static/` (`bennugd64.pkg`) |
| `ps4` | [PlayStation 4](ports/ps4/README.md) | `dist/ps4-x86_64-static/` (`bennugd64.pkg`) |
| `ps5` | [PlayStation 5](ports/ps5/README.md) | `dist/ps5-x86_64-static/` (`bennugd64-ps5-title.zip`) |
| `pandora` | [OpenPandora](ports/pandora/README.md) | `dist/pandora-arm-static/` (`bennugd64.pnd`) |
| `zeebo` | [Zeebo](ports/zeebo/README.md) | `dist/zeebo-arm-static/` (`bgdi.elf`) |
| `wii` | [Nintendo Wii](ports/wii/README.md) | `dist/wii-powerpc-static/` (`apps/bennugd64/boot.dol`) |
| `macos` / `macos shared` / `macos libretro` | [macOS](ports/macos/README.md) | `dist/macos-x86_64-{static,shared,libretro}/` |
| `macos arm64` / `macos arm64 shared` / `macos arm64 libretro` | [macOS](ports/macos/README.md) | `dist/macos-arm64-{static,shared,libretro}/` |
| `windows` / `windows shared` / `windows libretro` | [Windows](ports/windows/README.md) | `dist/windows-x86_64-{static,shared,libretro}/` |
| `xbox` | [Xbox](ports/xbox/README.md) | `dist/xbox-i386-static/` |
| `xbox360` | [Xbox 360](ports/xbox360/README.md) | `dist/xbox360-powerpc-static/` |

CMake assembles the Docker commands with the SDK options for the selected preset. Before launching standalone builds for Pandora, Xbox, Xbox 360, and Zeebo, CMake reuses cached dependency sources or fetches them with `curl`. The port guides cover the packaging and installation steps for each target.

## Libretro (RetroArch)

For a native build, use the `libretro` preset. The dedicated build directory
lets the native core coexist with Docker builds. Use `--prefix` to pick the
installation directory.

```shell
cmake --preset libretro -B build-libretro-native
cmake --build build-libretro-native
cmake --install build-libretro-native --prefix dist/libretro
```

CMake installs the core, its `.info` file, and `INSTALL.md`. For a Docker SDK,
pass `libretro` after the port and any variant.

```shell
bash scripts/build.sh switch libretro
bash scripts/build.sh ios simulator libretro
```

On desktop, load the core with RetroArch `-L` and a `.dcb` or `.dat` as content.
Keep game assets next to the DCB.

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

Intel Mac: `dist/macos-x86_64-libretro/bennugd_libretro.dylib`. Optional: copy `ports/libretro/src/bennugd_libretro.info` next to the core if you install it into RetroArch’s `cores/` folder.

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

Pinned dependency versions live in `versions.env`. The launcher and CI use the same CMake reader for literal `NAME=VALUE` lines. Native Linux packages are listed in `ports/linux/Dockerfile`.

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
| `wasm-libretro` | `build-wasm-libretro` | [Emscripten static Libretro core](ports/wasm/README.md#libretro) |
| `windows-libretro` | `build-windows-libretro` | MinGW-w64 `bennugd_libretro.dll` |
| `macos-x86_64-libretro` / `macos-arm64-libretro` | `build-macos-*-libretro` | osxcross `bennugd_libretro.dylib` |
| `windows-static` / `windows-shared` | `build-windows-*` | MinGW-w64 from Linux |
| `wasi` | `build-wasi` | [`bgdc.wasm`](ports/wasi/README.md) |
| `wasm-host` | `build-host` | Native `bgdc` for wasm demos |
| `android-host` | `build-android-host` | Native `bgdc` for Android demo DCBs |
| `android-arm64` | `build-android-arm64` | NDK `libmain.so` (needs `ANDROID_NDK`) |
| `switch-host` | `build-switch-host` | Native `bgdc` for Switch demo DCBs |
| `switch-aarch64` | `build-switch-aarch64` | libnx `bgdi.elf` (needs `DEVKITPRO`) |
| `switch-package` | `build-switch-package` | [Switch NRO and RomFS](ports/switch/README.md) |
| `dreamcast-host` | `build-dreamcast-host` | Native `bgdc` for Dreamcast demo DCBs |
| `dreamcast-sh4` | `build-dreamcast-sh4` | KallistiOS `bgdi.elf` (needs `KOS_BASE`) |
| `dreamcast-package` | `build-dreamcast-package` | [Dreamcast CDI and demos](ports/dreamcast/README.md) |
| `psp-host` | `build-psp-host` | Native `bgdc` for PSP demo DCBs |
| `psp-mips` | `build-psp-mips` | pspdev `bgdi.elf` (needs `PSPDEV`) |
| `psp-package` | `build-psp-package` | [PSP EBOOT.PBP and demos](ports/psp/README.md) |
| `vita-host` | `build-vita-host` | Native `bgdc` for Vita demo DCBs |
| `vita-arm` | `build-vita-arm` | vitasdk `bgdi` (needs `VITASDK`) |
| `vita-package` | `build-vita-package` | [Vita VPK and bundled demo](ports/vita/README.md) |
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
| `ps2-package` | `build-ps2-package` | [PS2 bootable ISO and demos](ports/ps2/README.md) |
| `ps3-host` | `build-ps3-host` | Native `bgdc` for PS3 demo DCBs |
| `ps3-ppu` | `build-ps3-ppu` | PSL1GHT `bgdi.elf` (needs `PS3DEV`) |
| `ps3-package` | `build-ps3-package` | [PS3 homebrew PKG and demos](ports/ps3/README.md) |
| `ps4-host` | `build-ps4-host` | Native `bgdc` for PS4 demo DCBs |
| `ps4-x86_64` | `build-ps4-x86_64` | OpenOrbis `bgdi.elf` (needs `OO_PS4_TOOLCHAIN`) |
| `ps4-package` | `build-ps4-package` | [PS4 homebrew PKG and demos](ports/ps4/README.md) |
| `ps5-host` | `build-ps5-host` | Native `bgdc` for PS5 demo DCBs |
| `ps5-x86_64` | `build-ps5-x86_64` | ps5-payload-sdk `bgdi.elf` (needs `PS5_PAYLOAD_SDK`) |
| `pandora-host` | `build-pandora-host` | Native `bgdc` for Pandora demo DCBs |
| `pandora-arm` | `build-pandora-arm` | Ångström `bgdi` (needs `TOOLCHAIN=/opt/openpandora`) |
| `zeebo-host` | `build-zeebo-host` | Native `bgdc` for Zeebo demo DCBs |
| `zeebo-arm` | `build-zeebo-arm` | arm-none-eabi `bgdi.elf` (needs `ZEEBO_TOOLCHAIN=/opt/zeebo`) |
| `wii-host` | `build-wii-host` | Native `bgdc` for Wii demo DCBs |
| `wii-powerpc` | `build-wii-powerpc` | libogc `bgdi.elf` (needs `DEVKITPRO`) |
| `wii-package` | `build-wii-package` | [Wii Homebrew Channel package](ports/wii/README.md) |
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

Use `--preset shared` for shared modules. Its default install prefix is `dist/linux-shared`. Pass `--prefix` to `cmake --install` to choose a local destination.

Standalone package presets build the host demo compiler when needed and install the
finished package under `dist/`. The Docker launcher prepares the SDK environment
and runs the corresponding CMake preset. With the SDK already
configured, run the preset directly. For example, with the PS5 SDK image:

```shell
cmake --preset ps5-package
cmake --build --preset ps5-package
cmake --install build-ps5-package
```

| Package preset | Artifact |
|----------------|----------|
| `android-package` | `bennugd64.apk` (requires the NDK and Gradle) |
| `ios-package` / `tvos-package` | Unsigned device `bgdi.app` (osxcross) |
| `ios-simulator-cross-package` / `tvos-simulator-cross-package` | Simulator `bgdi.app` (osxcross) |
| `ios-simulator-package` / `tvos-simulator-package` | Simulator `bgdi.app` (Xcode on macOS, install with `--config Debug`) |
| `pandora-package` | `bennugd64.pnd` |
| `ps5-package` | Payload `bgdi.elf` and `bennugd64-ps5-title.zip` |
| `wasm-package` | Browser player, WASI compiler, and IDE (configure with `emcmake cmake --preset wasm-package`) |
| `xbox-package` | `default.xbe` and XISO |
| `xbox360-package` | `xenon.elf` and demos |
| `zeebo-package` | BREW application directories with MIF and MOD files |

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

CTest (`ctest --preset static`) checks the `bgdc`/`bgdi` banners and compiles `ports/shared/assets/demos/hello.prg` to a `.dcb`. Shared presets skip the hello compile (modules live under `modules/` only after install). Windows cross-builds skip CTest (the `.exe` files cannot run on Linux).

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

The launcher and the Docker build matrix in CI use the same CMake Git version resolver. The launcher passes the result as `BENNUGD_VERSION` unless you set that variable yourself.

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

The compiler and browser interpreter use separate WebAssembly toolchains.

| Artifact | Toolchain | What it is |
|----------|-----------|------------|
| [`bgdc.wasm`](ports/wasi/README.md) | [wasi-sdk](https://github.com/WebAssembly/wasi-sdk) (WASI p1) | Cross-platform **compiler**. Run with Wasmtime (or any WASI runtime). |
| [`bgdi.html` / `bgdi.wasm`](ports/wasm/README.md) | [Emscripten](https://emscripten.org/) | Browser **interpreter**. Needs a `.dcb` compiled ahead of time. |

## Web and API documentation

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

## CI/CD

Run `cmake -P ports/shared/cmake/PortMatrix.cmake` to validate the port configuration and print the CI build matrix locally.

- CI reads its build matrix from `ports/<port>/ci.json`. Each job gets the Docker image settings from `scripts/build.sh <port> image-config`, builds the image with Buildx, and calls `scripts/build.sh` to run the CMake presets. Linux, Windows, and osxcross (x86_64 and arm64) also build shared modules. Pages deploys the `web-wasm32-static` artifact.
- WASI — host `BuildPreset.cmake` with the `wasi` preset and CTest (Wasmtime) → `bennugd64-<tag>-wasi-wasm32-static.zip`

On any git tag (for example `1.2.3`), that tag is the version in the `bgdc`/`bgdi` banners, `BUILD_INFO.txt`, and archive names (`bennugd64-<tag>-<os>-<arch>-static` or `-shared`; wasm zips for `web-wasm32-static` and `wasi-wasm32-static`; Android zip for `android-arm64-static`; Switch zip for `switch-aarch64-static`; Dreamcast zip for `dreamcast-sh4-static`; PSP zip for `psp-mips-static`; Vita zip for `vita-arm-static`; tvOS zips for `tvos-arm64-static` and `tvos-simulator-arm64-static`; iOS zips for `ios-arm64-static` and `ios-simulator-arm64-static`; PS2 zip for `ps2-mips-static`; PS3 zip for `ps3-ppu-static`; PS4 zip for `ps4-x86_64-static`; Pandora zip for `pandora-arm-static`; Zeebo zip for `zeebo-arm-static`; Wii zip for `wii-powerpc-static`). The workflow publishes a GitHub Release with archives that embed zlib, libpng, SDL3, SDL3_mixer and the bundled DES library statically (WASI archives embed only zlib and DES; the Android APK ships shared `libSDL3.so` + `libmain.so`; the Switch NRO links SDL3 statically from the devkitPro fork; the Dreamcast CDI links SDL3 statically from the GPF Dreamcast fork; the PSP PBP links SDL3 statically from the pspdev packages; the Vita VPK links official SDL3 statically from FetchContent; the tvOS `.app` links official SDL3 statically with Metal; the iOS `.app` links official SDL3 statically with Metal; the PS2 ISO links official SDL3 statically from FetchContent; the PS3 PKG links SDL3 statically from the onesixromcom PSL1GHT fork; the Pandora PND links official SDL3 statically against the Ångström sysroot; the Wii DOL links SDL3 statically from the libogc2 fork). OS graphics/audio libraries may still be required at runtime on native builds.
