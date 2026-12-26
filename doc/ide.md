# Interpreter modes

Static desktop builds for Linux, macOS and Windows ship two interpreters. `bgdi`
runs games and has no IDE integration, so it keeps the interpreter loop free of
debugger checks. `bgdi-debug` is the same runtime with both integrations and is
the one an IDE or `bgdi-dap` starts. Web builds ship `bgdi-debug.js` with the
debugger only. Compile the game with source information for debugging.

```sh
bgdc -g -o game.dcb main.prg
bgdi game.dcb
bgdi-debug --debug game.dcb
bgdi-debug --debug --listen 4711 game.dcb
bgdi-debug --debug --listen-nowait 4711 game.dcb
bgdi-debug --embedded game.dcb
bgdi-debug --embedded --debug game.dcb
```

`bgdi --debug` and `bgdi --embedded` fail with a message that points to
`bgdi-debug`.

Put the switches before the DCB in either order. Arguments after the DCB
belong to the game. The existing `-d` diagnostic option and the
[mod_debug overlay](../DEBUG.md) remain independent.

## Host interface

- With `--debug`, the VM emits tab-separated records prefixed by `@dbg`
  on stdout. The first statement pauses. Read through the `E` record before
  writing a command followed by a newline to stdin. Send `c` to continue.
  Keep reading stdout while the game runs. Closing stdin ends the session,
  at a stop or while the game runs. Only debug trusted programs.
- Send `q` at a stop or while the game runs to end it.
- With `--debug --listen [host:]port` (Linux and macOS), the interpreter
  listens on TCP before it starts the game and waits for one connection.
  `--listen-nowait` starts the game at once instead. The host defaults to
  `127.0.0.1`. While a debugger is connected, stdin, stdout and stderr are
  the connection, with the same records and commands. A connection made while
  the game runs pauses it at the next statement and receives the stop. When
  the connection closes, the game drops breakpoints and data breakpoints,
  runs on and listens again on the same port. Meanwhile game output goes to
  the original stdout and stderr, without `@dbg` records. Port 0 picks a free
  port; the interpreter reports it on stderr. `bgdi-dap` connects through an
  [attach request](dap.md#attach-over-tcp).
- With `--embedded`, set `FPG_PLAYER_FILE` to a private writable file
  initialized to zero and sized to [PlayerBuffer](../core/debugger/playerbuffer.h).
  The host owns this file. The interpreter publishes RGB32 frames by setting
  `ready` to 1. After copying pixels the host resets it to 0 and supplies
  keyboard and pointer state. A negative value signals an oversized frame.
  Without the switch the interpreter ignores this variable.
- Emscripten builds support `--debug` through `bgdi-debug.js` and
  `bgdi-debug.wasm`. The host supplies commands via `globalThis.debugInput`
  and embeds the existing canvas directly. The web IDE does this through a
  DAP adapter in the page; see [Web IDE](dap.md#web-ide).

## Building

Use `-DBENNUGD_ENABLE_DEBUGGER=OFF` or
`-DBENNUGD_ENABLE_EMBEDDED_PLAYER=OFF` to omit the corresponding integration
from `bgdi-debug`; with both off, no `bgdi-debug` is built. Only the runtime and
module sources that change with them are compiled twice. See
[bgdi and bgdi-debug](bgdi-debug.md) for the build and for adding debugger code
to a source.
The extensions are disabled for shared modules, libretro and console targets.
`ctest -R ide.modes` runs `tests/ide_modes.py`, which exercises the four modes
of `bgdi-debug`, the invalid inputs and the rejection in `bgdi`. Pass a folder
with `bgdc`, `bgdi` and `bgdi-debug` to run it against an installation.

The IDE integration in `core/debugger` was adapted from div-ide. This is a
modified BennuGD runtime, with hooks in the interpreter and native modules.
