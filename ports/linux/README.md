# Linux

Run the commands below from the repository root. See the [common build guide](../../BUILDING.md) for prerequisites and build modes.

```shell
cmake -P scripts/build.cmake static
cmake -P scripts/build.cmake shared
cmake -P scripts/build.cmake libretro
```

Artifacts are written to `dist/linux-static/`, `dist/linux-shared/`, and
`dist/linux-libretro/`.

The [toolchain image](Dockerfile) lists the system packages for a native Linux build.
