# Sega Dreamcast

Run the commands below from the repository root. See the [common build guide](../../BUILDING.md) for prerequisites and build modes.

Needs Docker. `ports/dreamcast/Dockerfile` is a toolchain image built for **linux/amd64** (SH4 host tools are x86_64; on Apple Silicon Docker uses qemu). It does not clone this repo or bake Bennu into the image.

The toolchain image is [`kallistios/dc-kos-toolchain`](https://hub.docker.com/r/kallistios/dc-kos-toolchain) (KallistiOS, `sh-elf` GCC 14, CMake, Ninja, `mkdcdisc`). `mkdcdisc` writes IP.BIN; the old `nold360/kallistios-sdk` Hub image is not used (Buildx cannot COPY layers from that 2021 image).

```shell
make dreamcast
```

That configures native `bgdc` (`dreamcast-host`), compiles `ports/shared/assets/demos/*.prg`, cross-compiles `bgdi.elf` with KallistiOS (`dreamcast-sh4`), and runs `mkdcdisc` to produce `dist/dreamcast-sh4-static/bennugd64.cdi`. The ISO ships `hello.dcb` as `main.dcb` (loaded from `/cd/`). Burn or emulate the `.cdi`, or send `bgdi.elf` with `dc-tool`. Extra files can go on the ISO next to `main.dcb`.

SDL3 comes from the [GPF SDL `dreamcastSDL3`](https://github.com/GPF/SDL/tree/dreamcastSDL3) branch (KallistiOS video/audio). Modules are linked into `bgdi.elf`.
