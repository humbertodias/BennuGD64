# PlayStation 3

Run the commands below from the repository root. See the [common build guide](../../BUILDING.md) for prerequisites and build modes.

The [toolchain image](Dockerfile) adds the [`hldtux/ps3dev`](https://hub.docker.com/r/hldtux/ps3dev) SDK to Ubuntu 24.04 on **linux/amd64**. It provides PSL1GHT, the PPU compiler, and the tools for building `EBOOT.BIN` and packaging a PKG.

```shell
cmake -P scripts/build.cmake ps3
```

Inside the toolchain container or a shell configured with PSL1GHT, run the same CMake workflow directly:

```shell
cmake --preset ps3-package
cmake --build --preset ps3-package
cmake --install build-ps3-package
```

CMake builds the native compiler with the `host` preset, compiles the demos in the build directory, and cross-compiles the interpreter using the settings from `ps3-ppu`. It prepares the ELF and `EBOOT.BIN`, then packages the demos and metadata under title ID `BGD300001` and content ID `UP0000-BGD300001_00-0000000000000000`. Installation puts `bennugd64.pkg`, `bgdi.elf`, `EBOOT.BIN`, and `main.dcb` in `dist/ps3-ppu-static/`. Install the PKG on a CFW PS3 using Package Manager or MMCM.

**Where `main.dcb` goes** (first match wins):

1. `/dev_usb000/bennugd64/main.dcb` — USB drop-in
2. `/dev_hdd0/tmp/bennugd64/main.dcb`
3. `/dev_hdd0/game/BGD300001/USRDIR/main.dcb` — bundled in the PKG (`hello.dcb` from `ports/shared/assets/demos/hello.prg`)
4. `/app_home/main.dcb` — ps3load / debugger
5. cwd as `main.dcb`

Other assets (FPG, WAV, …) also go in those search paths. Compile with a `bgdc` built with the `host` preset, not a random desktop Bennu.

If none of those files exist, the screen lists the paths. CROSS / START / SELECT quits. XMB has no console; copy `/dev_hdd0/tmp/bennugd64/bgdi.log` after a silent close. SELECT is Escape (hello's `key(_esc)`); START is Enter.

SDL3 comes from the [onesixromcom/SDL](https://github.com/onesixromcom/SDL) `ps3` branch (PSL1GHT RSX). Modules are linked into `bgdi.elf`.
