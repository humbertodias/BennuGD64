# PlayStation Vita

Run the commands below from the repository root. See the [common build guide](../../BUILDING.md) for prerequisites and build modes.

Needs Docker. `ports/vita/Dockerfile` is a toolchain image from [`vitasdk/vitasdk`](https://hub.docker.com/r/vitasdk/vitasdk) (Ubuntu 24.04, `arm-vita-eabi-gcc`, `vita-elf-create` / `vita-make-fself` / `vita-pack-vpk`). Host gcc and Ninja are installed for native `bgdc`. The image is linux/amd64 and linux/arm64.

```shell
make vita
```

That configures native `bgdc` (`vita-host`), compiles `ports/shared/assets/demos/*.prg`, cross-compiles `bgdi` with vitasdk (`vita-arm`), and packs `dist/vita-arm-static/bennugd64.vpk` (title id `BGDV00001`). Install the VPK on a jailbroken Vita.

**Where `main.dcb` goes** (first match wins):

1. `ux0:/data/bennugd64/main.dcb` — drop-in game (create the folder in VitaShell; name must be `main.dcb`)
2. `app0:/main.dcb` — bundled in the VPK (`hello.dcb` from `ports/shared/assets/demos/hello.prg`)
3. `app0:/` cwd as `main.dcb`

Other assets (FPG, WAV, palettes, …) also go in `ux0:/data/bennugd64/` or next to the DCB in the VPK. Compile with the matching `vita-host` `bgdc`, not a random desktop Bennu.

On **real hardware**, relative `fopen` does not follow POSIX cwd the way Vita3K does. The interpreter prefixes asset opens with the directory that held `main.dcb` (`ux0:/data/bennugd64/` or `app0:/`) so both the emulator and a device see the same files.

For **Streets of Rage Remake**, copy the **entire** install into `ux0:/data/bennugd64/` (not only the DCB): `palettes/`, `mod/`, maps, and so on, plus `main.dcb` (rename `SorR.dat` if needed). In `mod/system.txt`, handheld ports use `PSP`. The interpreter keeps SoRR's 16-bit buffer (GXM uploads RGB565), turns vsync off, and sets ARM/bus/GPU to 444/222/222; Vita3K will still look smooth, the device no longer software-scales to 960x544.

If none of those files exist, the screen lists the paths (same idea as the PS2 missing-DCB help). CROSS / START / SELECT quits. LiveArea has no console; copy `ux0:/data/bennugd64/bgdi.log` after a silent close. SELECT is Escape (hello's `key(_esc)`); START is Enter.

Crashes write `ux0:/data/psp2core-*-eboot.bin.psp2dmp` (gzip ELF core). Copy it off the Vita and:

```shell
python3 ports/vita/scripts/parse-dmp.py ~/psp2core-….psp2dmp dist/vita-arm-static/bgdi.elf
```

Use the unstripped `bgdi.elf` from the same build, not `eboot.bin`. For disassembly around PC: [vita-parse-core](https://github.com/xyzz/vita-parse-core) (`python2 main.py dump.psp2dmp bgdi.elf`) with `arm-vita-eabi-addr2line` on `PATH`.

SDL3 is FetchContent (official Vita GXM backend). Modules are linked into `bgdi`.
