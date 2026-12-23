# PlayStation Vita

Run the commands below from the repository root. See the [common build guide](../../BUILDING.md) for prerequisites and build modes.

The [toolchain image](Dockerfile) is based on [`vitasdk/vitasdk`](https://hub.docker.com/r/vitasdk/vitasdk) and provides the Vita SDK, CMake, Ninja, and a host C compiler on **linux/amd64** and **linux/arm64**.

```shell
cmake -P scripts/build.cmake vita
```

Inside the toolchain container or a shell configured with the Vita SDK, run the same CMake workflow directly:

```shell
cmake --preset vita-package
cmake --build --preset vita-package
cmake --install build-vita-package
```

CMake builds the native compiler with the `host` preset, compiles the demos in the build directory, and cross-compiles the interpreter using the settings from `vita-arm`. It packages the executable, `main.dcb`, and `key2joy.cfg` into `dist/vita-arm-static/bennugd64.vpk` with title ID `BGDV00001`. The install directory also provides `eboot.bin`, `main.dcb`, and the unstripped `bgdi.elf` for debugging. Install the VPK on a jailbroken Vita.

**Where `main.dcb` goes** (first match wins):

1. `ux0:/data/bennugd64/main.dcb` — drop-in game (create the folder in VitaShell; name must be `main.dcb`)
2. `app0:/main.dcb` — bundled in the VPK (`hello.dcb` from `ports/shared/assets/demos/hello.prg`)
3. `app0:/` cwd as `main.dcb`

Other assets (FPG, WAV, palettes, …) also go in `ux0:/data/bennugd64/` or next to the DCB in the VPK. Compile with a `bgdc` built with the `host` preset, not a random desktop Bennu.

On **real hardware**, relative `fopen` does not follow POSIX cwd the way Vita3K does. The interpreter prefixes asset opens with the directory that held `main.dcb` (`ux0:/data/bennugd64/` or `app0:/`) so both the emulator and a device see the same files.

For **Streets of Rage Remake**, copy the **entire** install into `ux0:/data/bennugd64/` (not only the DCB): `palettes/`, `mod/`, maps, and so on, plus `main.dcb` (rename `SorR.dat` if needed). In `mod/system.txt`, handheld ports use `PSP`. The interpreter keeps SoRR's 16-bit buffer (GXM uploads RGB565), turns vsync off, and sets ARM/bus/GPU to 444/222/222; Vita3K will still look smooth, the device no longer software-scales to 960x544.

If none of those files exist, the screen lists the paths (same idea as the PS2 missing-DCB help). CROSS / START / SELECT quits. LiveArea has no console; copy `ux0:/data/bennugd64/bgdi.log` after a silent close. SELECT is Escape (hello's `key(_esc)`); START is Enter.

Crashes write `ux0:/data/psp2core-*-eboot.bin.psp2dmp` (gzip ELF core). Copy it off the Vita and:

```shell
python3 ports/vita/scripts/parse-dmp.py ~/psp2core-….psp2dmp dist/vita-arm-static/bgdi.elf
```

Use the unstripped `bgdi.elf` from the same build, not `eboot.bin`. For disassembly around PC: [vita-parse-core](https://github.com/xyzz/vita-parse-core) (`python2 main.py dump.psp2dmp bgdi.elf`) with `arm-vita-eabi-addr2line` on `PATH`.

SDL3 is FetchContent (official Vita GXM backend). Modules are linked into `bgdi`.
