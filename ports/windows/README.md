# Windows (MinGW-w64)

Run the commands below from the repository root. See the [common build guide](../../BUILDING.md) for prerequisites and build modes.

```shell
bash scripts/build.sh windows
bash scripts/build.sh windows shared
bash scripts/build.sh windows libretro
```

Artifacts are written to `dist/windows-x86_64-static/`, `dist/windows-x86_64-shared/`, and
`dist/windows-x86_64-libretro/`.

The [toolchain image](Dockerfile) uses MinGW-w64 to cross-compile Windows binaries.
