[![CI/CD](https://github.com/humbertodias/BennuGD64/actions/workflows/ci.yml/badge.svg)](https://github.com/humbertodias/BennuGD64/actions/workflows/ci.yml)
[![GitHub Pages](https://github.com/humbertodias/BennuGD64/actions/workflows/pages.yml/badge.svg)](https://github.com/humbertodias/BennuGD64/actions/workflows/pages.yml)
[![Ask DeepWiki](https://img.shields.io/badge/Ask-DeepWiki-blue?logo=bookstack)](https://deepwiki.com/humbertodias/BennuGD64)
![GitHub all releases](https://img.shields.io/github/downloads/humbertodias/BennuGD64/total)

# BennuGD64

A fork of [BennuGD](https://www.bennugd.org/) for modern 64-bit architectures.

## Install

`bgdc` (compiler) and `bgdi` (interpreter). `bennugd64` is the static build. `bennugd64-shared` loads modules from `modules/` (`.so` / `.dylib` / `.dll`) and also ships `libbgdrtm`. Install one of them: both put the same binaries on `PATH`.

macOS and Linux x86_64:

```shell
brew install humbertodias/tap/bennugd64
brew install humbertodias/tap/bennugd64-shared
```

Windows:

```shell
scoop bucket add humbertodias https://github.com/humbertodias/homebrew-tap
scoop install humbertodias/bennugd64
scoop install humbertodias/bennugd64-shared
```

<details>
<summary>Libretro core</summary>

```shell
bash scripts/build.sh macos arm64 libretro
bash scripts/build.sh switch libretro
```

See the [native Libretro build instructions](BUILDING.md#libretro-retroarch) to use the `libretro` CMake preset.

Load the core in [RetroArch](https://www.retroarch.com/) with `-L` and open a `.dcb` / `.dat`. Keep game assets next to that file. Desktop, Android, iOS, tvOS, and Pandora produce a shared core; most consoles produce a static `bennugd_libretro.a`.

```shell
# macOS (Apple Silicon)
/Applications/RetroArch.app/Contents/MacOS/RetroArch \
  -L dist/macos-arm64-libretro/bennugd_libretro.dylib \
  /path/to/game/main.dcb

# Linux
retroarch -L dist/linux-libretro/bennugd_libretro.so /path/to/game/main.dcb

# Windows
retroarch.exe -L dist/windows-x86_64-libretro/bennugd_libretro.dll C:\path\to\game\main.dcb
```

</details>

## Build

Use CMake presets with a local toolchain. The [build guide](BUILDING.md) covers
dependencies and Docker toolchains.

```shell
cmake --preset static
cmake --build --preset static
cmake --install build-static --prefix dist/bennugd64
```

<details>
<summary>Docker ports</summary>

```shell
bash scripts/build.sh switch
bash scripts/build.sh wasm
bash scripts/build.sh macos arm64
bash scripts/build.sh windows shared
```

</details>

## Getting started

* [BennuGD documentation](https://divhub.github.io/bennugd-website/docs/) — the language.
* [Web player](https://humbertodias.github.io/BennuGD64/) — run `.dcb` games in the browser.
* [Web IDE](https://humbertodias.github.io/BennuGD64/ide/) — edit `.prg`, compile with `bgdc.wasm`, and run in the browser.
* [API reference](https://humbertodias.github.io/BennuGD64/docs/) — C runtime, compiler, and modules.
* [FPG Editor](https://github.com/humbertodias/fpg-editor/) — create and edit FPG files.
* [In-game debugger](DEBUG.md) — `bgdc -g`, `mod_debug`, then step processes in `bgdi`.
