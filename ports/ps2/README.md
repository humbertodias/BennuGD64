# PlayStation 2

Run the commands below from the repository root. See the [common build guide](../../BUILDING.md) for prerequisites and build modes.

Needs Docker. `ports/ps2/Dockerfile` is a toolchain image built for **linux/amd64** (Emotion Engine host tools are x86_64; on Apple Silicon Docker uses qemu). It does not clone this repo or bake Bennu into the image.

The toolchain image is [`ps2dev/ps2dev`](https://hub.docker.com/r/ps2dev/ps2dev) (`mips64r5900el-ps2-elf-gcc`, ps2sdk, gsKit, `bin2c`). Host gcc and Ninja are installed for native `bgdc`. USB `usbd.irx` / `usbhdfsd.irx` are embedded like the historical BennuGD PS2 port.

```shell
make ps2
```

That configures native `bgdc` (`ps2-host`), compiles `ports/shared/assets/demos/*.prg`, cross-compiles `bgdi.elf` with ps2dev (`ps2-mips`), and stages `dist/ps2-mips-static/` (`bgdi.elf`, `main.dcb`, `SYSTEM.CNF`, `bennugd64.iso`).

**Where `main.dcb` goes:** always in the **same folder as `bgdi.elf`**. The Docker build already copies `hello.dcb` there as `main.dcb`. The ISO has the same files as ISO 9660 `MAIN.DCB` / `BGDI.ELF`.

PCSX2 (ISO / cdrom):

1. **File → Open** `dist/ps2-mips-static/bennugd64.iso` (or put the ISO in the disc tray and boot it).
2. The interpreter keeps CDVD mounted (no IOP reset), loads `cdfs:` and reads `cdrom0:\MAIN.DCB;1`.

PCSX2 (Host Filesystem — no USB image needed):

1. Leave `bgdi.elf` and `main.dcb` together in `dist/ps2-mips-static/` (do not open a copy of the ELF from another directory).
2. **Settings → Emulation → Enable Host Filesystem.** The interpreter keeps `host:` mounted (no IOP reset) and loads `host:main.dcb`. Without HostFS, `host:` is empty and you get a message asking for `main.dcb`.
3. **File → Open** `bgdi.elf` (not the ISO).

uLaunchELF on USB: copy the whole folder to the stick and run `bgdi.elf`; that path resets IOP and looks for `mass:/MAIN.DCB`. Put your game's `main.dcb` next to the ELF.

SDL3 is the official PS2 gsKit backend (FetchContent). zlib and libpng come from ps2sdk-ports so they match the headers already on the EE include path. Modules are linked into `bgdi.elf`.
