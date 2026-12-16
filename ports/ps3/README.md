# PlayStation 3

Run the commands below from the repository root. See the [common build guide](../../BUILDING.md) for prerequisites and build modes.

Needs Docker. `ports/ps3/Dockerfile` is a toolchain image built for **linux/amd64** (PPU host tools are x86_64; on Apple Silicon Docker uses qemu). It does not clone this repo or bake Bennu into the image.

The image copies [`hldtux/ps3dev`](https://hub.docker.com/r/hldtux/ps3dev) (`powerpc64-ps3-elf-gcc` / `ppu-gcc`, PSL1GHT, `sprxlinker`, `make_self_npdrm`, `sfo.py`, `pkg.py`) onto Ubuntu 24.04. Host gcc and Ninja are installed for native `bgdc`.

```shell
make ps3
```

That configures native `bgdc` (`ps3-host`), compiles `ports/shared/assets/demos/*.prg`, cross-compiles `bgdi.elf` with PSL1GHT (`ps3-ppu`), then packs `dist/ps3-ppu-static/bennugd64.pkg` (title id `BGD300001`, content id `UP0000-BGD300001_00-0000000000000000`). Install the PKG on a CFW PS3 (Package Manager / MMCM).

**Where `main.dcb` goes** (first match wins):

1. `/dev_usb000/bennugd64/main.dcb` — USB drop-in
2. `/dev_hdd0/tmp/bennugd64/main.dcb`
3. `/dev_hdd0/game/BGD300001/USRDIR/main.dcb` — bundled in the PKG (`hello.dcb` from `ports/shared/assets/demos/hello.prg`)
4. `/app_home/main.dcb` — ps3load / debugger
5. cwd as `main.dcb`

Other assets (FPG, WAV, …) also go in those search paths. Compile with the matching `ps3-host` `bgdc`, not a random desktop Bennu.

If none of those files exist, the screen lists the paths. CROSS / START / SELECT quits. XMB has no console; copy `/dev_hdd0/tmp/bennugd64/bgdi.log` after a silent close. SELECT is Escape (hello's `key(_esc)`); START is Enter.

SDL3 comes from the [onesixromcom/SDL](https://github.com/onesixromcom/SDL) `ps3` branch (PSL1GHT RSX). Modules are linked into `bgdi.elf`.
