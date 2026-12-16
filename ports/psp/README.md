# PlayStation Portable

Run the commands below from the repository root. See the [common build guide](../../BUILDING.md) for prerequisites and build modes.

Needs Docker. `ports/psp/Dockerfile` is a toolchain image built for **linux/amd64** (psp-gcc host tools are x86_64; on Apple Silicon Docker uses qemu). It does not clone this repo or bake Bennu into the image.

The toolchain image is [`pspdev/pspdev`](https://hub.docker.com/r/pspdev/pspdev) (`psp-gcc` GCC 15, pspsdk, CMake, packaged SDL3, `pack-pbp` / `mksfoex`). Host gcc and Ninja are installed for native `bgdc`.

```shell
make psp
```

That configures native `bgdc` (`psp-host`), compiles `ports/shared/assets/demos/*.prg`, cross-compiles `bgdi.elf` with pspdev (`psp-mips`), and runs `pack-pbp` to produce `dist/psp-mips-static/EBOOT.PBP`. The game folder ships `hello.dcb` as `main.dcb`. Copy the folder to `ms0:/PSP/GAME/bennugd64/` on a homebrew PSP (or open `EBOOT.PBP` in PPSSPP). Put your game's `main.dcb` next to `EBOOT.PBP`.

For **Streets of Rage Remake**, copy the **entire** SoRR install folder (not just the DCB): `mod/`, `palettes/`, etc., plus `SorR.dat` or `main.dcb` beside `EBOOT.PBP`. In `mod/system.txt`, set the first line after the comments to `PSP` (not `PC`) so menus and controls match handheld ports. SoRR is a large game (~300 MB DCB); it may run in PPSSPP on a PC but can run out of memory on real PSP hardware.

SDL3 and SDL3_mixer come from the pspdev packages (Allegrex GU/audio). Modules are linked into `bgdi.elf`.
