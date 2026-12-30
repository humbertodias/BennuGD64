# Zeebo

Run the commands below from the repository root. See the [common build guide](../../BUILDING.md) for prerequisites and build modes.

Needs Docker. `ports/zeebo/Dockerfile` starts from [`hldtux/zeebo-sdk`](https://hub.docker.com/r/hldtux/zeebo-sdk), published from [humbertodias/docker-brew-sdk](https://github.com/humbertodias/docker-brew-sdk). That image provides a little-endian ARM11 compiler (`arm-none-eabi`, soft-float, newlib) and Wine/`elf2mod` for **linux/amd64**. Later runs reuse `bennugd64-zeebo`. It does not clone this repo or bake Bennu into the image.

```shell
cmake -P scripts/build.cmake zeebo
```

That configures native `bgdc` (`host`), compiles `ports/shared/assets/demos/*.prg`, and cross-compiles `bgdi.elf` (`zeebo-arm`) into `dist/zeebo-arm-static/`. The ELF is ARMv6, ARM state, soft-float, little-endian, and exports `AEEMod_Load`. The image includes Qualcomm `elf2mod.exe` and 32-bit Wine. The same command writes the SD card layout:

```text
mif/bgdi.mif
mod/bgdi/bgdi.mod
mod/bgdi/main.dcb
mod/bgdi/udata/
```

Copy `mif/` and `mod/` to the root of the SD card. The `.mif` names the applet BennuGD64 (class `0x0100B6D1`) and comes from `ports/zeebo/assets/bgdi.brx`. Put this console's test signature at `mod/bgdi/bgdi.sig`. That signature is issued for the handset IMEI, so the build does not create it. `elf2mod` comes from the image. Set `ZEEBO_TOOLSET` only to mount a different copy over `/opt/brew-toolset`.

SDL3 uses the dummy video driver and a software renderer at the console's VGA size, 640×480. There is no hardware FPU.

Files go through BREW's `IFileMgr` (`src/zeebo_file.c`, `src/zeebo_dirent.c`): reading and writing, removing and renaming files, making and removing folders, `stat` and the folder listing that `GLOB` and `DIRREAD` use. Paths are relative to the module's folder, which bgdi's `/` stands for; `CD` keeps the current folder in the port. The method slots are the ones zeebx-core lists from the firmware's vtables, and zeebx runs `tests/native/files.prg` as the host does; no console has run them.

zeebx's `run` report shows only the first 40 lines of the semihosting log, where `say` goes (`SEMIHOSTING_LINES` in its `frontends/cli/src/main.rs`): a program that prints more seems to stop there, but it goes on.

## Hardware

Tectoy Zeebo: Qualcomm MSM7201A, ARM1136 at 528 MHz, soft-float, little-endian, 128 MB RAM, VGA 640×480. The system software is Qualcomm BREW 4.0.2, not Linux. Shipped modules are little-endian, which is what Zeebx loads.

There is no hardware FPU. Floating point goes through libgcc soft-float helpers.
