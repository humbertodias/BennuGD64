# bgdi and bgdi-debug

Static desktop builds (Linux, macOS, Windows) and the web build produce two
interpreters from the same runtime:

| Binary | Purpose | IDE integrations |
|--------|---------|------------------|
| `bgdi` | Run games | None |
| `bgdi-debug` | Run games under an IDE, `bgdi-dap` or a web debugger host | `--debug` and `--embedded` (desktop), `--debug` (web) |

Players and published games use `bgdi`. Editors, `bgdi-dap` and the IDE hosts
described in [Interpreter modes](ide.md) start `bgdi-debug`. Shared-module,
Libretro and console builds have no IDE integrations, so they build only
`bgdi`. The shared release packages borrow `bgdi-debug` from the static build
(see [Packaging](#packaging)).

## Why two binaries

The debugger hooks run inside the interpreter loop. They cost time even
without `--debug`, because every statement and system call tests whether a
debugger is attached. On a tight loop the hooks made `bgdi` about 30% slower
(macOS arm64, static Release build, best of five runs):

| Interpreter | Loop, DCB without `-g` | Loop, DCB with `-g` |
|-------------|-----------------------:|--------------------:|
| `bgdi` | 0.79 s | 0.98 s |
| `bgdi-debug` | 1.04 s | 1.43 s |

This is a microbenchmark. Real games spend more time in native modules, so
the difference there is smaller, but `bgdi` no longer pays it at all. The
size difference is small: `bgdi-debug` adds about 55 KB to a 4.5 MB `bgdi`.

## What changes between them

Two compile definitions select the integrations:

| Definition | Option | Adds |
|------------|--------|------|
| `BGD_IDE_DEBUGGER` | `BENNUGD_ENABLE_DEBUGGER` | `--debug`: breakpoints, stepping, variables, profiler, reverse execution (`core/debugger/`) |
| `BGD_EMBEDDED_PLAYER` | `BENNUGD_ENABLE_EMBEDDED_PLAYER` | `--embedded`: shared video and input through `FPG_PLAYER_FILE` |

The options default to ON where the integrations are supported. With both
OFF, CMake builds no `bgdi-debug`. The definitions are never global: only
`bgdi-debug` and its copies of the sources below are compiled with them.

`bgdi --debug` and `bgdi --embedded` fail with a message that points to
`bgdi-debug`.

## How the build works

Both interpreters link the same runtime (`bgdrtm`) and module libraries. Only
the sources whose code depends on the definitions are compiled twice:

| Owner | Sources |
|-------|---------|
| `bgdi` / `bgdi-debug` | `core/bgdi/src/main.c` |
| `bgdrtm` | `interpreter.c`, `core/bgdcore/src/strings.c` and `core/bgdcore/src/files.c` (bgdcore's, compiled with bgdrtm's settings) |
| `grbase` | `g_grlib.c`, `g_pal.c` |
| `render` | `g_frame.c`, `g_instance.c` |
| `video` | `g_video.c` |
| `key` | `libkey.c` |
| `mod_flic`, `mod_grproc`, `mod_map`, `mod_sound`, `mod_wm` | `mod_flic.c`, `mod_grproc.c`, `mod_map.c`, `mod_sound.c`, `mod_wm.c` |

The libraries keep the copy without the definitions, which is what `bgdi`
uses. [cmake/IdeVariant.cmake](../cmake/IdeVariant.cmake) compiles a second
copy of each source into an object library named `<owner>_ide`, with the
definitions and the owner's include directories. `bgdi-debug` links those
objects directly, ahead of the libraries.

A linker only takes a member out of a static library to resolve a symbol that
is still undefined. The `_ide` objects already define every symbol of their
sources, so the library copy never enters `bgdi-debug`. If the two copies
ever define different symbols, the link fails with a duplicate symbol error
instead of mixing them silently. This relies on the default linker behavior:
do not link these libraries with `--whole-archive` or `-all_load`.

`bgdi-debug` copies the sources and link libraries of `bgdi` at the end of
`core/bgdi/src/CMakeLists.txt`. Settings applied to `bgdi` after that point do
not reach `bgdi-debug`.

## Adding debugger code to a source

When a runtime or module source starts using `BGD_IDE_DEBUGGER`,
`BGD_EMBEDDED_PLAYER`, `BGD_TRACE`, `bgdi_debugging`, `bgdi_embedded` or a
header from `core/debugger/`:

1. Keep the source in its owner target as before.
2. Register it at the end of the owner's `CMakeLists.txt`, after
   `target_link_libraries`:

   ```cmake
   bennugd_ide_sources (render g_frame.c g_instance.c)
   ```

3. Build and run the tests below. If you skip step 2, `bgdi-debug` links the
   library copy without the integrations, and the feature silently does
   nothing in it.

To list the sources that need registration:

```sh
git grep -ln 'BGD_IDE_DEBUGGER\|BGD_EMBEDDED_PLAYER\|BGD_TRACE\|bgdi_debugging\|bgdi_embedded\|debugger/' \
  -- '*.c' ':!core/debugger'
```

Every file it prints, except `core/bgdi/src/main.c`, must appear in a
`bennugd_ide_sources` call.

## Testing

```sh
cmake --preset static
cmake --build --preset static
ctest --preset static --output-on-failure
```

| Test | Checks |
|------|--------|
| `smoke.bgdi.help`, `smoke.bgdi-debug.help` | Both interpreters start and print their banner; `bgdi-debug` lists `--debug` |
| `ide.modes` | The four modes of `bgdi-debug`, invalid inputs, and that `bgdi` rejects `--debug` and `--embedded` |
| `dap.integration` | `bgdi-dap` driving `bgdi-debug` over DAP |
| `dap.attach` | `bgdi-dap` attaching over TCP to `bgdi-debug --debug --listen` (not on Windows) |

`tests/ide_modes.py` also accepts an installation folder that holds `bgdc`,
`bgdi` and `bgdi-debug`.

To confirm that `bgdi` carries no debugger code, check that it has no
`editor_` symbols:

```sh
nm build-static/core/bgdi/src/bgdi | grep -c editor_          # 0
nm build-static/core/bgdi/src/bgdi-debug | grep -c editor_    # more than 0
```

## Packaging

| Package | Files |
|---------|-------|
| Linux, macOS, Windows `*-static` | `bgdi`, `bgdi-debug`, `bgdi-dap`, `bgdc` |
| `web-wasm32-static` | `bgdi.js`/`.wasm`/`.data` and `bgdi-debug.js`/`.wasm`/`.data` |
| Linux, macOS, Windows `*-shared` | `bgdi`, `bgdc`, `modules/`, plus `bgdi-debug` and `bgdi-dap` from the static package |
| Libretro, consoles | `bgdi` only |

A shared build cannot make its own `bgdi-debug`. There the sources that change
with the integrations live in shared libraries (`libbgdrtm`, `libgrbase`,
`mod_map` and others), which `bgdi` and every module load at run time. A
second, debug copy of those libraries would have to win over the normal one in
each module's library lookup, and Linux, macOS and Windows resolve libraries
differently. Instead, the release job copies the static `bgdi-debug`, `bgdi-dap`,
the nlohmann-json license and the MinGW runtime DLLs into the matching shared package. The
static interpreter has every module built in, so it does not use `modules/`; it
runs the same DCB files. A local build with the `shared` preset does not include
them.

The web IDE in `ports/wasm/ide` does not use `--debug`, so it loads `bgdi.js`.
`bgdi-debug.data` holds the same demo files as `bgdi.data`.

`bgdi-dap` starts `bgdi-debug` from its own folder, the build tree or `PATH`.
Set the launch configuration's `interpreter` to use another path.
