# OpenPandora

Run the commands below from the repository root. See the [common build guide](../../BUILDING.md) for prerequisites and build modes.


Needs Docker. `ports/pandora/Dockerfile` is a toolchain image built for **linux/amd64** (Ångström host tools are x86_64; on Apple Silicon Docker uses qemu). It does not clone this repo or bake Bennu into the image.

The toolchain image is [`scummvm/dockerized-toolchains:openpandora`](https://hub.docker.com/r/scummvm/dockerized-toolchains) (`arm-angstrom-linux-gnueabi` GCC 8.3, glibc 2.9 sysroot, CMake, Ninja).

```shell
bash scripts/build.sh pandora
```

That configures native `bgdc` (`pandora-host`), compiles `ports/shared/assets/demos/*.prg`, cross-compiles `bgdi` for Cortex-A8 (`pandora-arm`), and runs `mksquashfs` to produce `dist/pandora-arm-static/bennugd64.pnd`. The PND ships `hello.dcb` as `main.dcb`. Copy the `.pnd` to the Pandora SD card, or run `./bgdi` next to `main.dcb`. Extra files can go in the PND next to `main.dcb`.

SDL3 is the official Linux X11 software backend (the Ångström sysroot has no GLES). Modules are linked into `bgdi`.
