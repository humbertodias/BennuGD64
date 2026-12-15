# WASI compiler (`bgdc.wasm`)

Run the commands below from the repository root. See the [common build guide](../../BUILDING.md) for prerequisites and build modes.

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
wasmtime --dir=. ./dist/wasi-wasm32-static/bgdc.wasm -- -o ports/shared/assets/demos/hello.dcb ports/shared/assets/demos/hello.prg
```

You can also pass an existing toolchain without `BENNUGD_WASI`:

```shell
cmake -B build-wasi \
  -DCMAKE_TOOLCHAIN_FILE="$WASI_SDK_PATH/share/cmake/wasi-sdk-p1.cmake" \
  -DUSE_LIBDES=ON
```
