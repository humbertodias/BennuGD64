# Apple tvOS

Run the commands below from the repository root. See the [common build guide](../../BUILDING.md) for prerequisites and build modes.

Needs **Docker** (osxcross + an iPhoneOS.sdk retargeted at tvOS). The interpreter is a flat unsigned `bgdi.app`; compile `.prg` in the image with a `bgdc` built with the `host` preset.

```shell
cmake -P scripts/build.cmake tvos
```

The `tvos-package` preset builds `bgdc` with the `host` preset, compiles the demos and bundles `hello.dcb` as `main.dcb` in `dist/tvos-arm64-static/bgdi.app`. Sign on a Mac before installing on an Apple TV (`codesign` / Xcode). **Do not install this `.app` in Simulator** — it is `appletvos`, so SpringBoard opens it and the process dies at once.

For the tvOS Simulator:

```shell
cmake -P scripts/build.cmake tvos-simulator-cross-package
```

The Docker build uses the osxcross `tvos-simulator-cross-package` preset and installs `dist/tvos-simulator-arm64-static/bgdi.app`. On a Mac, `cmake -P scripts/build.cmake tvos-simulator-package` builds with Xcode on the host instead. Optional: `BENNUGD_BUNDLE_IDENTIFIER` (default `org.bennugd64.player`) and `BENNUGD_BUNDLE_NAME` (default `BennuGD64`).

A GitHub Simulator zip (or a Finder unzip of a Linux zip) drops the execute bit and has no ad-hoc signature, so SpringBoard opens `bgdi.app` and the process dies at once. On a Mac, from the extracted folder:

```shell
bash sim-install.sh
```

That runs `chmod +x`, `codesign --sign -`, and `xcrun simctl install booted` if a Simulator is already booted.

`bgdi` looks for `main.dcb` in Documents (`SDL_GetPrefPath("bennugd64", "bgdi")`) first, then next to the executable via `SDL_GetBasePath()`. Files in `ports/tvos/assets/contents/` are copied to the `.app` root, where the package supplies the demo `main.dcb`. Put the **entire** game tree next to the DCB. Relative paths are resolved against that directory; absolute paths are unchanged. Compile with a `bgdc` built with the `host` preset.

Siri Remote / Game Controller: D-pad is arrows, click/A is Space, Play/Pause is Enter, Menu/B is Escape. Phantom SDL Escape is cleared so `hello.prg` does not exit immediately.

SDL3 is FetchContent (Metal). Modules are linked into `bgdi.app`. The deployment target is `TVOS_DEPLOYMENT_TARGET` in `versions.env`. The image skips `actool` (no App Icon catalog).

On a Mac with Xcode, configure and build with `cmake --preset tvos-simulator-package` and `cmake --build --preset tvos-simulator-package`. Install the Simulator bundle with `cmake --install build-tvos-simulator-package --config Debug`.
