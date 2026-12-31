[![CI/CD](https://github.com/humbertodias/BennuGD64/actions/workflows/ci.yml/badge.svg)](https://github.com/humbertodias/BennuGD64/actions/workflows/ci.yml)
[![GitHub Pages](https://github.com/humbertodias/BennuGD64/actions/workflows/pages.yml/badge.svg)](https://github.com/humbertodias/BennuGD64/actions/workflows/pages.yml)
[![Ask DeepWiki](https://img.shields.io/badge/Ask-DeepWiki-blue?logo=bookstack)](https://deepwiki.com/humbertodias/BennuGD64)
![GitHub all releases](https://img.shields.io/github/downloads/humbertodias/BennuGD64/total)

# BennuGD64

A fork of [BennuGD](https://www.bennugd.org/) for modern 64-bit architectures.

## Install

Choose one method to install `bgdc` (compiler) and `bgdi` (interpreter).
The default build is static. The Bash and PowerShell scripts replace the entire
`BENNUGD_HOME` directory (default `$HOME/bennugd`). Keep your projects elsewhere.

<details>
<summary>Linux, macOS or Git Bash</summary>

```sh
curl -fsSL https://raw.githubusercontent.com/humbertodias/BennuGD64/main/scripts/install.sh | bash
```

For shared modules, replace `| bash` with `| BENNUGD_LINKAGE=shared bash`.

</details>

<details>
<summary>Windows PowerShell</summary>

```powershell
irm https://raw.githubusercontent.com/humbertodias/BennuGD64/main/scripts/install.ps1 | iex
```

For shared modules, run `$env:BENNUGD_LINKAGE = "shared"` first.

</details>

<details>
<summary>Homebrew (macOS or Linux x86_64)</summary>

```sh
brew install humbertodias/tap/bennugd64
```

</details>

<details>
<summary>Scoop (Windows)</summary>

```powershell
scoop bucket add humbertodias https://github.com/humbertodias/homebrew-tap
scoop install humbertodias/bennugd64
```

</details>

For shared modules with Homebrew or Scoop, use `bennugd64-shared`.
After installation, open a new terminal and run `bgdc -help` and `bgdi -help`.

## Build

<details>
<summary>Native build with CMake</summary>

Use CMake presets with a local toolchain. The [build guide](BUILDING.md) covers
dependencies and Docker toolchains.

```shell
cmake --preset static
cmake --build --preset static
cmake --install build-static --prefix dist/bennugd64
```

</details>

<details>
<summary>Docker ports</summary>

```shell
cmake -P scripts/build.cmake switch
cmake -P scripts/build.cmake wasm
cmake -P scripts/build.cmake macos-arm64-static
cmake -P scripts/build.cmake windows-shared
```

</details>

<details>
<summary>Libretro core</summary>

```shell
cmake -P scripts/build.cmake macos-arm64-libretro
cmake -P scripts/build.cmake switch-aarch64-libretro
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

## Getting started

* [BennuGD documentation](https://divhub.github.io/bennugd-website/docs/) — the language.
* [Web player](https://humbertodias.github.io/BennuGD64/) — run `.dcb` games in the browser.
* [Web IDE](https://humbertodias.github.io/BennuGD64/ide/) — edit `.prg`, compile with `bgdc.wasm`, and run in the browser.
* [API reference](https://humbertodias.github.io/BennuGD64/docs/) — C runtime, compiler, and modules.
* [FPG Editor](https://github.com/humbertodias/fpg-editor/) — create and edit FPG files.
* [Editor extensions](https://github.com/humbertodias/BennuGD64-extensions) — VS Code and Zed: highlighting, `bgdc-lsp` language features and debugging with `bgdi-dap`, locally or on another machine over SSH.
* [Debug Adapter Protocol](doc/dap.md) — use `bgdi-dap` with an editor that supports DAP over standard I/O.
* [Language server](doc/lsp.md) — completion, go to definition, hover and errors as you type with `bgdc-lsp`.
* [Interpreter modes](doc/ide.md) — run games with `bgdi`; embed or debug them with `bgdi-debug`.
* [bgdi and bgdi-debug](doc/bgdi-debug.md) — why there are two interpreters, how they are built, and how to add debugger code.
* [Native builds](doc/native.md) — compile a `.prg` to C and build one executable for desktop or a console port, with or without the interpreter (`bgdc --native`, `--project`, `--standalone`).
* [bgdp](doc/bgdp.md) — print the engine and version of a DCB, and its bytecode: `-c` with the source lines of `bgdc -g`, `--dump` as `bgdi` traces it.
* [In-game debugger](DEBUG.md) — `bgdc -g`, `mod_debug`, then step processes in `bgdi`.
