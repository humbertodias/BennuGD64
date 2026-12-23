# PlayStation Portable

Run the commands below from the repository root. See the [common build guide](../../BUILDING.md) for prerequisites and build modes.

The [toolchain image](Dockerfile) is based on [`pspdev/pspdev`](https://hub.docker.com/r/pspdev/pspdev). It provides the PSP SDK, SDL3, CMake, Ninja, and a host C compiler on **linux/amd64**.

```shell
cmake -P scripts/build.cmake psp
```

Inside the toolchain container or a shell configured with the PSP SDK, run the same CMake workflow directly:

```shell
cmake --preset psp-package
cmake --build --preset psp-package
cmake --install build-psp-package
```

CMake builds the native compiler with the `host` preset, compiles the demos in the build directory, and cross-compiles the interpreter using the settings from `psp-mips`. It fixes the imports in a copy of `bgdi.elf`, generates `PARAM.SFO`, and packages both files into `EBOOT.PBP`. Installation puts these files and the demos in `dist/psp-mips-static/`, with `hello.dcb` as `main.dcb`.

Copy the folder to `ms0:/PSP/GAME/bennugd64/` on a homebrew PSP or open `EBOOT.PBP` in PPSSPP. Put your game's `main.dcb` next to `EBOOT.PBP`.

For **Streets of Rage Remake**, copy the **entire** SoRR install folder (not just the DCB): `mod/`, `palettes/`, etc., plus `SorR.dat` or `main.dcb` beside `EBOOT.PBP`. In `mod/system.txt`, set the first line after the comments to `PSP` (not `PC`) so menus and controls match handheld ports. SoRR is a large game (~300 MB DCB); it may run in PPSSPP on a PC but can run out of memory on real PSP hardware.

SDL3 comes from the pspdev package (Allegrex GU/audio). The build compiles SDL3_mixer and libxmp from source and links them into `bgdi.elf` with the BennuGD modules.
