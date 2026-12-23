# PlayStation 4

Run the commands below from the repository root. See the [common build guide](../../BUILDING.md) for prerequisites and build modes.

Needs Docker. `ports/ps4/Dockerfile` is a toolchain image built for **linux/amd64** (OpenOrbis host tools are x86_64; on Apple Silicon Docker uses qemu). It does not clone this repo or bake Bennu into the image.

The image unpacks [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) (`OO_PS4_TOOLCHAIN`, `create-fself`, `PkgTool.Core`, `create-gp4`) onto Ubuntu 24.04 with clang/lld. Host gcc and Ninja are installed for native `bgdc`.

```shell
cmake -P scripts/build.cmake ps4
```

Inside the toolchain container or a shell configured with OpenOrbis, run the same CMake workflow directly:

```shell
cmake --preset ps4-package
cmake --build --preset ps4-package
cmake --install build-ps4-package
```

CMake builds the native compiler with the `host` preset, compiles the demos in the build directory, and cross-compiles the interpreter using the settings from `ps4-x86_64`. It prepares `eboot.bin` and builds the PKG using the title ID and content ID from [`assets/pkg.env`](assets/pkg.env). Installation puts the PKG, ELF, `eboot.bin`, `main.dcb`, and `key2joy.cfg` in `dist/ps4-x86_64-static/`. Install the PKG on a jailbroken PS4.

**Where `main.dcb` goes** (first match wins):

1. `/mnt/usb0/bennugd64/main.dcb` — USB drop-in
2. `/data/bennugd64/main.dcb`
3. `/app0/main.dcb` — bundled in the PKG (`hello.dcb` from `ports/shared/assets/demos/hello.prg`)
4. cwd as `main.dcb`

Other assets (FPG, WAV, …) also go in those search paths. Compile with a `bgdc` built with the `host` preset, not a random desktop Bennu.

If none exists, a fallback pattern is displayed. CROSS / OPTIONS quits. Copy
`/data/bennugd64/bgdi.log` after a silent close. OPTIONS is Enter; touch pad is
Escape. The log captures stdout/stderr from startup and records common fatal
signals before the process exits, when the OpenOrbis signal layer receives
them.

Official SDL3 for PS4 is NDA-only and OpenOrbis ships SDL2. Bennu therefore
keeps upstream SDL3 for software surfaces, codecs and mixing, while its
PS4 layer talks directly to the public OpenOrbis APIs:

- `sceVideoOut`: double-buffered 1920×1080 software presentation;
- `sceAudioOut`: F32 stereo at 48 kHz, fed by `MIX_Generate`;
- `scePad`: DualShock keys and `JOY_*` axes/buttons/hats.
- `libkernel`: frame timing, without SDL's Linux event/timer paths.

The PS4 port does not create an `SDL_Window`, pump SDL events or use SDL's
software renderer. Bennu draws into SDL surfaces and the platform presenter
copies each completed frame directly to VideoOut.

The CMake packaging step requires `sce_module/libc.prx` and
`sce_module/libSceFios2.prx` from the OpenOrbis SDK. It generates the Bennu icon
and installs the production package as `bennugd64.pkg`.
