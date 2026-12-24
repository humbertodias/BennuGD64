# Edit BennuGD64 with a language server

`bgdc-lsp` is a [Language Server Protocol](https://microsoft.github.io/language-server-protocol/)
server for BennuGD sources. It reads framed JSON-RPC messages from stdin and
writes responses and notifications to stdout, like `bgdi-dap` does for
debugging. It offers:

| Feature | LSP request |
|---------|-------------|
| Compiler errors and warnings while you type | `textDocument/publishDiagnostics` |
| Completion: keywords, module functions, constants, types, globals, locals, processes, and the parameters and private variables of the current process; members after `name.` | `textDocument/completion` |
| Go to definition, including into included files | `textDocument/definition` |
| Hover: declaration, type, constant value, module of a function, members of a type; for a documented module function, its description and parameters | `textDocument/hover` |
| Parameters of the process or module function being called, with names and descriptions for documented module functions | `textDocument/signatureHelp` |
| Outline: processes with their parameters and private variables, types with their members, constants, globals and locals | `textDocument/documentSymbol` |
| Auto-import: functions and constants of modules the program does not import yet complete after the rest, and accepting one adds the `import` line | `textDocument/completion` (`additionalTextEdits`) |
| Quick fix "Import mod_…" on an unknown name that a module exports | `textDocument/codeAction` |

## How it works

The server does not parse BennuGD itself. For every change it runs the
compiler on the program the document belongs to:

```sh
bgdc --symbols report.json --overlay game.prg unsaved-copy.prg game.prg
```

`--symbols` makes `bgdc` write the declarations it saw, with their file and
line, and the first error, instead of a DCB. `--overlay` reads a file from
another path, so the analysis sees the editor's unsaved text. The compiler
resolves `include`, `#define`, `import` and the functions of each module, so
the editor sees exactly what a build sees. The report format is described at
the top of `core/bgdc/src/c_symbols.c`.

An analysis of a 800-line program takes about 3 ms in `bgdc` and under 10 ms
through the server (macOS arm64).

### Which program a file belongs to

A file that only declares processes for another program cannot be compiled on
its own, so the server analyses it through the program that includes it:

1. When the client starts the server, it compiles the `.prg` files of the
   workspace (up to 64, three folders deep, skipping hidden and `build*`
   folders) to learn their `include` statements.
2. A file that one of them includes is analysed through it.
3. Otherwise the file is analysed on its own. Without a main `BEGIN` block,
   `bgdc --symbols` does not report a missing main program.

Set `mainFile` (see below) when the workspace holds several programs that
include the same file.

## Limits

- **One error at a time.** `bgdc` stops at the first error, like a build.
  Symbols declared before it stay available; completion uses them.
- **No references or rename.** The compiler records where each name is
  declared, not where it is used.
- **Columns are found by name.** The compiler records lines only. The server
  finds the declared name on its line, so two declarations of the same name on
  one line point at the first.
- **Members of process types.** Completion after `name.` lists the members of
  `TYPE`s and inline `STRUCT`s, not the public variables of a process type.
- **Modules come from the compiler's folders only.** An analysis loads the
  modules of a shared `bgdc` from its `modules/` folder and the others beside
  it, never from the system library path or the source folder, so opening a
  folder cannot load a library from it. A static `bgdc` has its modules built in.
- **Module functions** have no source location: hover shows their signature
  and module, and go to definition does nothing.
- **Auto-import needs a static `bgdc`.** It lists the exports of the `mod_*`
  modules built into the compiler; a shared `bgdc` reports none. A `lib*`
  module comes with the `mod_*` modules that need it, so its constants are
  not offered on their own. The import line goes after the file's last
  `import` (with a `;` if that line has one), else after a `PROGRAM` line,
  else at the top.
- **A quick fix needs the error on that name.** `bgdc` reports only the first
  error, and an unknown function only at the end of the program ("Undefined
  procedure"), so a second unknown name gets its fix after the first is fixed.

## Function documentation

A module exports each function with parameter types only, so `bgdc` reports
`MAP_PUT(int, int, int, int, int)`. Parameter names and descriptions come from a
Doxygen comment right before the C function that implements the export, as in
`modules/mod_math/mod_math.c`:

```c
/**
 * @brief The distance between two points.
 * @param x1 Horizontal position of the first point
 * @param y1 Vertical position of the first point
 * @param x2 Horizontal position of the second point
 * @param y2 Vertical position of the second point
 * @return Distance, rounded towards zero
 */
static int math_fget_dist( INSTANCE * my, intptr_t * params )
```

- **`@brief`** marks a comment for editors; comments without it are left out.
  Text after a blank line adds a paragraph to the description. A line that
  does not start a tag continues the one before.
- **`@param`** tags name the parameters in the order of the types in the
  module's `FUNC()` entry in `<module>_exports.h`, which gives the types: write
  the name and its description, not the type. There must be one per type.
- **`@return`** describes the result; leave it out when the result says nothing.
  Other tags, such as `@note`, appear in the Doxygen pages only.
- **Every name** a module exports for the C function, such as `LOAD_MAP` for
  `MAP_LOAD`, shares the comment. An overload with its own C function has its
  own comment.
- A function without the comment shows its types, as before.

The build collects the comments into `functions.json`
(`cmake/EmbedFunctionDocs.cmake`, run by `cmake/FunctionDocs.cmake`) and embeds
it in `bgdc-lsp`; the wasm package installs it as `ide/functions.json` for the
web IDE. With it, `bgdc-lsp` names the parameters in completion details,
signatures and hovers, describes the function and each parameter, and shows the
description in completion. The build stops when the number of `@param` tags
differs from the number of parameter types, when a comment with `@brief` is not
right before a function, or when the module does not export that function.
`tests/lsp.py` also checks every documented overload against the compiler's
exports. Describe what the implementation does, with units and ranges, such as
angles in thousandths of a degree.

Doxygen, which builds the C API reference (`doc/generate.sh`), warns that these
`@param` names are not among the C function's arguments (`my`, `params`); the
warnings do not stop it.

## The web IDE

The browser IDE in `ports/wasm/ide` (served from `dist/web-wasm32-static/ide/`)
has the same features without `bgdc-lsp`: it runs `bgdc.wasm --symbols` on the
project's sources, with the editor's unsaved text, about 300 ms after typing
stops, and answers in the page. `bennu-symbols.js` holds the queries, ported
from `bgdc-lsp`; `bennu-lang.js` connects them to Monaco. Differences:

- **The project root is the working directory.** A program compiles as
  `src/game.prg` from the root, so its `include` paths are relative to the
  root, as when the IDE builds it.
- **The program of a file** is the file itself for a `.prg`; for another
  source, the program that last included it, else the project's first `.prg`.
- **`import "…"`** completes the modules built into `bgdc.wasm`, from the
  report's `modules` list; `include "…"` completes the project's sources.
- **Go to definition** opens the target file in the IDE.
- **Auto-import and the quick fix** work as in `bgdc-lsp`; `bgdc.wasm` is
  static, so every module is offered.
- **Function documentation** comes from `ide/functions.json`, which the wasm
  package builds from the same comments and installs. Served from `ports/wasm/ide` without it, signatures show
  types only.

## Build and test

`bgdc-lsp` builds with `bgdc` on desktop hosts (Linux, macOS, Windows, static
or shared), in the full build or alone. Turn it off with `-DBENNUGD_BUILD_LSP=OFF`.

```sh
cmake --preset static                                  # add -G "Unix Makefiles" without Ninja
cmake --build --preset static --target bgdc-lsp        # also builds bgdc
ctest --preset static -R lsp --output-on-failure
cmake --install build-static --prefix dist/bennugd64   # with the other tools
```

The build leaves `build-static/bgdc-lsp`, which starts
`build-static/core/bgdc/src/bgdc`. The [Docker launcher](../BUILDING.md#docker)
installs it with the other tools of each desktop package:

```sh
cmake -P scripts/build.cmake static           # dist/linux-static/bgdc-lsp
cmake -P scripts/build.cmake windows-static   # dist/windows-x86_64-static/bgdc-lsp.exe
cmake -P scripts/build.cmake macos-arm64-static
```

A shared `bgdc` finds its modules only once installed, so the `shared` preset
registers no `lsp.integration` test. Run it on the installed tools instead:

```sh
python3 tests/lsp.py dist/linux-shared/bgdc-lsp dist/linux-shared/bgdc
```

`tests/lsp.py` drives the server through a session with a program and an
included file: errors in unsaved text, completion inside a process and after
a dot, definitions across files, hover, signature help and the outline.

## Client setup

Install `bgdc-lsp` next to `bgdc`; it starts the `bgdc` in its own folder or
the build tree. Start it with no arguments over stdio:

```sh
bgdc-lsp
bgdc-lsp --compiler /path/to/bgdc
```

`initializationOptions` may set:

| Option | Meaning |
|--------|---------|
| `compiler` | Path to `bgdc`, instead of the one next to `bgdc-lsp` |
| `mainFile` | The main program, absolute or relative to the first workspace folder |

The [VS Code extension](https://github.com/humbertodias/BennuGD64-extensions/blob/main/vscode/README.md) starts `bgdc-lsp` for
`.prg` files. Its settings `bennugd.serverPath`, `bennugd.compilerPath` and
`bennugd.mainFile` map to the server path and the two options above. Other
editors (Neovim, Helix, Emacs, Sublime Text) can start it as a stdio server
for `.prg` files with the same options.
