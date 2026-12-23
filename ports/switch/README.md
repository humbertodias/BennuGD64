# Nintendo Switch

Run the commands below from the repository root. See the [common build guide](../../BUILDING.md) for prerequisites and build modes.

The [toolchain image](Dockerfile) provides devkitA64, libnx, host GCC, CMake, and Ninja on **linux/amd64**. Build with Docker from the repository root:

```shell
cmake -P scripts/build.cmake switch
```

Inside the toolchain container or a local devkitA64 environment, run the same CMake workflow directly:

```shell
cmake --preset switch-package
cmake --build --preset switch-package
cmake --install build-switch-package
```

CMake builds the native compiler using the `host` preset, compiles the demos in the build directory, and cross-compiles `bgdi.elf` using the settings from `switch-aarch64`. It calls `nacptool` and `elf2nro` to create the NRO. Installation puts `bennugd64.nro`, `bgdi.elf`, `key2joy.cfg`, and `repack.py` in `dist/switch-aarch64-static/`.

The NRO RomFS ships `hello.dcb` as `main.dcb`. Copy the `.nro` to `sdmc:/switch/` on a homebrew Switch, or send it with `nxlink`. A `main.dcb` in `sdmc:/switch/bennugd64/` (the Ryujinx SD card included) is loaded instead of the RomFS game; other files in that folder are searched first. Delete that `main.dcb` to run the bundled demo again. The NRO also ships `key2joy.cfg`. A copy in `sdmc:/switch/bennugd64/key2joy.cfg` replaces it. The release zip includes `repack.py` to replace that RomFS. Face names follow position: cross is B, circle is A, square is Y, triangle is X, Plus is Enter, Minus is Escape.

SDL3 comes from the [devkitPro SDL](https://github.com/devkitPro/SDL) branch pinned as `SDL3_SWITCH_REF` in `versions.env` (homebrew video/audio). Modules are linked into `bgdi.elf`.
