# Emscripten interpreter (`bgdi`)

Run the commands below from the repository root. See the [common build guide](../../BUILDING.md) for prerequisites and build modes.

Needs Docker. `ports/wasm/Dockerfile` extends [`emscripten/emsdk`](https://hub.docker.com/r/emscripten/emsdk) with ninja (native `bgdc` is compiler-only; `emcmake` builds `bgdi`):

```shell
cmake -P scripts/build.cmake wasm
python3 -m http.server 8080 --directory dist/web-wasm32-static
```

Open `http://localhost:8080/`. Drop a `.dcb` plus assets (or a game folder) onto the page to run it. Every `ports/shared/assets/demos/*.dcb` is preloaded and listed as a bundled demo. Asyncify lets `SDL_Delay` yield to the browser.

`http://localhost:8080/ide/` opens the browser IDE: it compiles with
`bgdc.wasm` and runs the result in `bgdi`. Completion, hover, go to
definition, signatures, outline and errors while typing come from
`bgdc.wasm --symbols`; see [the language server guide](../../doc/lsp.md#the-web-ide).
**Debug** (F5) runs `bgdi-debug` with breakpoints, stepping, variables, watches
and a Debug Console, as in VS Code; see [the DAP guide](../../doc/dap.md#web-ide).

## Libretro

`cmake -P scripts/build.cmake wasm-libretro` builds the static core in Docker. With
Emscripten already active, use the preset directly.

```shell
emcmake cmake --preset wasm-libretro
cmake --build --preset wasm-libretro
cmake --install build-wasm-libretro
```

CMake installs the archive `bennugd_libretro.a`, its core info file and the
installation guide under `dist/web-wasm32-libretro/`.
