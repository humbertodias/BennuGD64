# Interpreter modes

Static desktop builds for Linux, macOS and Windows include both integrations.
The same interpreter runs standalone games and communicates with an IDE.
Compile the game with source information for debugging.

```sh
bgdc -g -o game.dcb main.prg
bgdi game.dcb
bgdi --debug game.dcb
bgdi --embedded game.dcb
bgdi --embedded --debug game.dcb
```

Put the switches before the DCB in either order. Arguments after the DCB
belong to the game. The existing `-d` diagnostic option and the
[mod_debug overlay](../DEBUG.md) remain independent.

## Host interface

- With `--debug`, the VM emits tab-separated records prefixed by `@dbg`
  on stdout. The first statement pauses. Read through the `E` record before
  writing a command followed by a newline to stdin. Send `c` to continue.
  Keep reading stdout while the game runs. Closing stdin at a stop ends the
  session. Only debug trusted programs.
- With `--embedded`, set `FPG_PLAYER_FILE` to a private writable file
  initialized to zero and sized to [PlayerBuffer](../core/debugger/playerbuffer.h).
  The host owns this file. The interpreter publishes RGB32 frames by setting
  `ready` to 1. After copying pixels the host resets it to 0 and supplies
  keyboard and pointer state. A negative value signals an oversized frame.
  Without the switch the interpreter ignores this variable.
- Emscripten builds support `--debug` through the same `bgdi.js` and
  `bgdi.wasm`. The host supplies commands via `globalThis.debugInput`
  and embeds the existing canvas directly.

## Building

Use `-DBENNUGD_ENABLE_DEBUGGER=OFF` or
`-DBENNUGD_ENABLE_EMBEDDED_PLAYER=OFF` to omit the corresponding integration.
The extensions are disabled for shared modules, libretro and console targets.
Run `python3 tests/ide_modes.py /path/to/tools` against a desktop build
containing both bgdc and bgdi to exercise the four modes and invalid inputs.

The IDE integration in `core/debugger` was adapted from div-ide. This is a
modified BennuGD runtime, with hooks in the interpreter and native modules.
