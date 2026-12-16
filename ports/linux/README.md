# Linux

Run the commands below from the repository root. See the [common build guide](../../BUILDING.md) for prerequisites and build modes.

```shell
bash scripts/build.sh linux
bash scripts/build.sh linux shared
bash scripts/build.sh linux libretro
```

Artifacts are written to `dist/linux-static/`, `dist/linux-shared/`, and
`dist/linux-libretro/`.

The [toolchain image](Dockerfile) lists the system packages for a native Linux build.
