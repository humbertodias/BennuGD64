# PlayStation 2

Run the commands below from the repository root. See the [common build guide](../../BUILDING.md) for prerequisites and build modes.

The [toolchain image](Dockerfile) is based on [`ps2dev/ps2dev`](https://hub.docker.com/r/ps2dev/ps2dev). It provides ps2sdk, gsKit, CMake, Ninja, a host C compiler, and xorriso on **linux/amd64**. The ELF embeds the USB modules `usbd.irx` and `usbhdfsd.irx`.

```shell
cmake -P scripts/build.cmake ps2
```

Inside the toolchain container or a shell configured with the PS2 SDK, run the same CMake workflow directly:

```shell
cmake --preset ps2-package
cmake --build --preset ps2-package
cmake --install build-ps2-package
```

CMake builds the native compiler with the `host` preset, compiles the demos in the build directory, and cross-compiles the interpreter using the settings from `ps2-mips`. It prepares the release ELF and builds `bennugd64.iso`. Installation puts the ISO, ELF, demos, `SYSTEM.CNF`, and `key2joy.cfg` in `dist/ps2-mips-static/`.

**Where `main.dcb` goes:** always in the **same folder as `bgdi.elf`**. The CMake package installs `hello.dcb` there as `main.dcb`. The ISO has the same files as ISO 9660 `MAIN.DCB` / `BGDI.ELF`.

PCSX2 (ISO / cdrom):

1. **File → Open** `dist/ps2-mips-static/bennugd64.iso` (or put the ISO in the disc tray and boot it).
2. The interpreter keeps CDVD mounted (no IOP reset), loads `cdfs:` and reads `cdrom0:\MAIN.DCB;1`.

PCSX2 (Host Filesystem — no USB image needed):

1. Leave `bgdi.elf` and `main.dcb` together in `dist/ps2-mips-static/` (do not open a copy of the ELF from another directory).
2. **Settings → Emulation → Enable Host Filesystem.** The interpreter keeps `host:` mounted (no IOP reset) and loads `host:main.dcb`. Without HostFS, `host:` is empty and you get a message asking for `main.dcb`.
3. **File → Open** `bgdi.elf` (not the ISO).

uLaunchELF on USB: copy the whole folder to the stick and run `bgdi.elf`; that path resets IOP and looks for `mass:/MAIN.DCB`. Put your game's `main.dcb` next to the ELF.

SDL3 is the official PS2 gsKit backend (FetchContent). zlib and libpng come from ps2sdk-ports so they match the headers already on the EE include path. Modules are linked into `bgdi.elf`.
