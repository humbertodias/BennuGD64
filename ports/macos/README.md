# macOS (osxcross)

Run the commands below from the repository root. See the [common build guide](../../BUILDING.md) for prerequisites and build modes.

```shell
cmake -P scripts/build.cmake macos-x86_64-static
cmake -P scripts/build.cmake macos-arm64-shared
cmake -P scripts/build.cmake macos-arm64-libretro
```

The first `macos` image build downloads a macOS SDK (Xcode license) and compiles [osxcross](https://github.com/tpoechtrager/osxcross); later runs reuse `bennugd64-macos`. SDL3 is built from FetchContent (not `osxcross-macports` / SDL2). SDK 10.10 is too old for SDL3; the image uses the SDK `MACOSX_SDK` with deployment target `OSXCROSS_OSX_VERSION_MIN`, both from `versions.env`.

Docker osxcross is the Linux → Mach-O path (`dist/macos-x86_64-*` or `dist/macos-arm64-*`). osxcross's `install_name_tool` leaves the binaries with no valid signature, and macOS on Apple Silicon kills a process whose pages do not match its signature. After install, `scripts/codesign.sh` ad-hoc signs every Mach-O in the stage with [`rcodesign`](https://github.com/indygreg/apple-platform-rs) (pinned in `versions.env`; `codesign` when run on a Mac), and `scripts/macho_signature_check.py` checks that the page hashes match the signatures. The build fails if one does not. Shared macOS archives from the internet are quarantined; dyld then refuses `@rpath` dylibs. Run `./unquarantine.sh` from the extracted folder (it `xattr -cr`s the directory and execs `./bgdi`). On a copy that still fails: `codesign --force --sign - ./bgdi ./bgdc ./*.dylib ./modules/*.dylib`.
