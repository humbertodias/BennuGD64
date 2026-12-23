# Sega Dreamcast

Run the commands below from the repository root. See the [common build guide](../../BUILDING.md) for prerequisites and build modes.

The [toolchain image](Dockerfile) is based on [`kallistios/dc-kos-toolchain`](https://hub.docker.com/r/kallistios/dc-kos-toolchain) and provides KallistiOS, `sh-elf` GCC 14, CMake, Ninja, and `mkdcdisc` on **linux/amd64**.

```shell
cmake -P scripts/build.cmake dreamcast
```

Inside the toolchain container or a local shell with the KallistiOS environment loaded, run the same CMake workflow directly:

```shell
cmake --preset dreamcast-package
cmake --build --preset dreamcast-package
cmake --install build-dreamcast-package
```

CMake builds the native compiler with the `host` preset, compiles the demos in the build directory, and cross-compiles `bgdi.elf` using the settings from `dreamcast-sh4`. It calls `mkdcdisc` to create the disc image. Installation puts `bennugd64.cdi`, `bgdi.elf`, and the demos in `dist/dreamcast-sh4-static/`.

The disc ships `hello.dcb` as `main.dcb`, loaded from `/cd/`. Burn or emulate the `.cdi`, or send `bgdi.elf` with `dc-tool`. Extra files can go on the ISO next to `main.dcb`.

SDL3 comes from the [GPF SDL](https://github.com/GPF/SDL) branch pinned as `SDL3_DREAMCAST_REF` in `versions.env` (KallistiOS video/audio). Modules are linked into `bgdi.elf`.
