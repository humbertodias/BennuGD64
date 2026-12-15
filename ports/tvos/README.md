# Apple tvOS

Run the commands below from the repository root. See the [common build guide](../../BUILDING.md) for prerequisites and build modes.

Needs **Docker** (osxcross + an iPhoneOS.sdk retargeted at tvOS). The interpreter is a flat unsigned `bgdi.app`; compile `.prg` in the image with `tvos-host` `bgdc`.

```shell
make tvos
```

That configures Linux `bgdc` (`tvos-host`), compiles `ports/shared/assets/demos/*.prg`, copies `hello.dcb` to `ports/tvos/assets/contents/main.dcb`, and builds `bgdi.app` (`tvos-arm64`) into `dist/tvos-arm64-static/`. Sign on a Mac before installing on an Apple TV (`codesign` / Xcode). **Do not install this `.app` in Simulator** — it is `appletvos`, so SpringBoard opens it and the process dies at once.

For the tvOS Simulator:

```shell
make tvos VARIANT=simulator
```

That uses osxcross (`tvos-simulator-arm64`) in the same Docker image and installs `dist/tvos-simulator-arm64-static/bgdi.app`. On a Mac, `scripts/build.sh tvos simulator` still uses the Xcode `tvos-simulator` preset. Optional: `BENNUGD_BUNDLE_IDENTIFIER` (default `org.bennugd64.player`) and `BENNUGD_BUNDLE_NAME` (default `BennuGD64`).

A GitHub Simulator zip (or a Finder unzip of a Linux zip) drops the execute bit and has no ad-hoc signature, so SpringBoard opens `bgdi.app` and the process dies at once. On a Mac, from the extracted folder:

```shell
bash sim-install.sh
```

That runs `chmod +x`, `codesign --sign -`, and `xcrun simctl install booted` if a Simulator is already booted.

**Where `main.dcb` goes:** files in `ports/tvos/assets/contents/` are copied to the `.app` root (flat bundle, same as PixTudio). `bgdi` looks for `main.dcb` in Documents (`SDL_GetPrefPath("bennugd64", "bgdi")`) first, then next to the executable via `SDL_GetBasePath()`. Put the **entire** game tree next to the DCB (not only `main.dcb`). Relative paths are resolved against that directory; absolute paths are unchanged. Compile with the matching `tvos-host` `bgdc`, not a random desktop Bennu.

Siri Remote / Game Controller: D-pad is arrows, click/A is Space, Play/Pause is Enter, Menu/B is Escape. Phantom SDL Escape is cleared so `hello.prg` does not exit immediately.

SDL3 is FetchContent (Metal). Modules are linked into `bgdi.app`. Deployment target is tvOS 15.0. The image skips `actool` (no App Icon catalog).

On a Mac with Xcode, `cmake --preset tvos-simulator` still builds a Simulator `.app` with the Xcode generator (not Docker).
