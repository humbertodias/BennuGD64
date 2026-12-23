# Apple iOS

Run the commands below from the repository root. See the [common build guide](../../BUILDING.md) for prerequisites and build modes.

Needs **Docker** (osxcross + iPhoneOS.sdk). The interpreter is a flat unsigned `bgdi.app`; compile `.prg` in the image with a `bgdc` built with the `host` preset.

```shell
cmake -P scripts/build.cmake ios
```

The `ios-package` preset builds `bgdc` with the `host` preset, compiles the demos and bundles `hello.dcb` as `main.dcb` in `dist/ios-arm64-static/bgdi.app`. Sign on a Mac before installing on a device (`codesign` / Xcode). **Do not install this `.app` in Simulator** — it is `iphoneos`.

For the iOS Simulator:

```shell
cmake -P scripts/build.cmake ios-simulator-cross-package
```

The Docker build uses the osxcross `ios-simulator-cross-package` preset and installs `dist/ios-simulator-arm64-static/bgdi.app`. On a Mac, `cmake -P scripts/build.cmake ios-simulator-package` builds with Xcode on the host instead. Optional: `BENNUGD_BUNDLE_IDENTIFIER` (default `org.bennugd64.player`) and `BENNUGD_BUNDLE_NAME` (default `BennuGD64`).

Same as tvOS: unzip on a Mac and run `bash sim-install.sh` from the extracted folder (or `bash ports/shared/scripts/apple/sim-install.sh /path/to/bgdi.app`). Do not install the **device** zip in Simulator.

`bgdi` looks for `main.dcb` in Documents (`SDL_GetPrefPath("bennugd64", "bgdi")`) first, then next to the executable via `SDL_GetBasePath()`. Files in `ports/ios/assets/contents/` are copied to the `.app` root, where the package supplies the demo `main.dcb`. Put the **entire** game tree next to the DCB. Relative paths are resolved against that directory; absolute paths are unchanged. Finder file sharing is on (`UIFileSharingEnabled`), so you can drop a DCB plus its asset folders into the app's Documents folder. Compile with a `bgdc` built with the `host` preset.

Gamepad / touch: D-pad and left-side stick are arrows, A / right-lower tap is Space, Start / right-upper tap is Enter, B is Escape. The system Home / Guide button is not mapped. Phantom SDL Escape is cleared so `hello.prg` does not exit immediately. Landscape only.

SDL3 is FetchContent (Metal). Modules are linked into `bgdi.app`. The deployment target is `IOS_DEPLOYMENT_TARGET` in `versions.env`. The image skips `actool` (no App Icon catalog).

On a Mac with Xcode, configure and build with `cmake --preset ios-simulator-package` and `cmake --build --preset ios-simulator-package`. Install the Simulator bundle with `cmake --install build-ios-simulator-package --config Debug`.
