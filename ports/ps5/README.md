# PlayStation 5

Run the commands below from the repository root. See the [common build guide](../../BUILDING.md) for prerequisites and build modes.

Needs Docker. `ports/ps5/Dockerfile` installs [ps5-payload-sdk](https://github.com/ps5-payload-dev/sdk) and the native application tools from [ProsperoStore](https://github.com/darkxex/ProsperoStore/tree/22d5a44a053b4dad4f3a5867fe39d262a80a1b8c/tooling/native).

```shell
cmake -P scripts/build.cmake ps5
```

The build compiles the demos with host `bgdc` and writes these files to `dist/ps5-x86_64-static/`:

- `bennugd64-ps5-title.zip` contains the `PPSA64001` native title folder.
- `bgdi.elf` is the standalone payload interpreter for an ELF loader.

The title folder runs on firmware **13.60** after **kstuff 1.13** and then **ShadowMountPlus**. ShadowMountPlus scans `/data/homebrew/` (internal) and `/mnt/usb0/homebrew/` through `/mnt/usb7/homebrew/` (USB). Extract the zip so the title id is the folder name, with no extra directory around it:

```text
/data/homebrew/PPSA64001/
├── eboot.bin
├── sce_sys/
│   ├── icon0.png
│   └── param.json
├── sce_module/
│   ├── libc.prx
│   └── libc.prx.LICENSE.txt
└── data/
    └── main.dcb
```

`eboot.bin` and `libc.prx` must stay executable (`755`). A copy that drops those bits will not start.

`/app0` is the running eboot's own folder. It does not appear in the file manager; that view shows `/data` and `/mnt`. The native title opens the first `main.dcb` it finds: `/mnt/usb0/bennugd64/`, `/mnt/ext0/bennugd64/`, `/mnt/ext1/bennugd64/`, `/data/bennugd64/`, `/user/homebrew/bennugd64/`, then `PPSA64001/data/main.dcb` under `/mnt/ext1/homebrew/`, `/mnt/ext0/homebrew/`, `/data/homebrew/` and `/mnt/usb0/homebrew/`, then `/app0/data/main.dcb` and `/app0/main.dcb`. To ship a different game, compile it with a `bgdc` built with the `host` preset and replace that `main.dcb`. Put the game's assets in the same directory.

**Standalone payload `main.dcb` search order** (first match wins):

1. `/mnt/usb0/bennugd64/main.dcb`
2. `/data/bennugd64/main.dcb`
3. `/user/homebrew/bennugd64/main.dcb`
4. `/app0/main.dcb`
5. `main.dcb` in the loader's working directory

Other assets (FPG, WAV, …) also go in those search paths. Compile with a `bgdc` built with the `host` preset.

If no DCB is found, the interpreter displays a fallback pattern. CROSS or OPTIONS quits the fallback screen. For a silent close, look for `/data/bennugd64/bgdi.log` or, for the native title, `/download0/bgdi.log`. The native title also emits an early marker to the PS5 kernel log. During gameplay, OPTIONS is Enter and the touch pad is Escape.

Upstream SDL3 has no Prospero video driver. Bennu keeps it for software surfaces and mixing, and talks to the payload SDK directly:

- `sceVideoOut`: double-buffered 1080p (or 4K when the output reports it);
- `scePad`: DualSense keys and `JOY_*` axes/buttons/hats;
- `sceAudioOut`: stereo audio at 48 kHz from SDL_mixer.

The port does not create an `SDL_Window`. Bennu draws into SDL surfaces and the presenter copies each frame to VideoOut.
