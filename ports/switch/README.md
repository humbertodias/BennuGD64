# Nintendo Switch

Run the commands below from the repository root. See the [common build guide](../../BUILDING.md) for prerequisites and build modes.

Needs Docker. `ports/switch/Dockerfile` is a toolchain image (`devkitpro/devkita64` plus host gcc, CMake, Ninja) built for **linux/amd64** (devkitA64 host tools are x86_64; on Apple Silicon Docker uses qemu). It does not clone this repo or bake Bennu into the image.

```shell
make switch
```

That configures native `bgdc` (`switch-host`), compiles `ports/shared/assets/demos/*.prg`, cross-compiles `bgdi.elf` with libnx (`switch-aarch64`), and runs `nacptool` / `elf2nro` to produce `dist/switch-aarch64-static/bennugd64.nro`. The NRO RomFS ships `hello.dcb` as `main.dcb`. Copy the `.nro` to `sdmc:/switch/` on a homebrew Switch, or send it with `nxlink`. A `main.dcb` in `sdmc:/switch/bennugd64/` (the Ryujinx SD card included) is loaded instead of the RomFS game; other files in that folder are searched first. Delete that `main.dcb` to run the bundled demo again. The NRO also ships `key2joy.cfg`. A copy in `sdmc:/switch/bennugd64/key2joy.cfg` replaces it. The release zip includes `repack.py` to replace that RomFS. Face names follow position: cross is B, circle is A, square is Y, triangle is X, Plus is Enter, Minus is Escape.

SDL3 comes from the [devkitPro SDL `switch-sdl-3.4`](https://github.com/devkitPro/SDL/tree/switch-sdl-3.4) branch (homebrew video/audio). Modules are linked into `bgdi.elf`.
