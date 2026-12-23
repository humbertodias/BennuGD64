# Android

Run the commands below from the repository root. See the [common build guide](../../BUILDING.md) for prerequisites and build modes.

Needs Docker. `ports/android/Dockerfile` is a toolchain image (JDK 17, Android SDK/NDK, CMake, Ninja, Gradle) built for **linux/amd64** (the NDK host tools are x86_64; on Apple Silicon Docker uses qemu). It does not clone this repo or bake Bennu into the image.

```shell
cmake -P scripts/build.cmake android
```

That configures native `bgdc` (`host`), compiles `ports/shared/assets/demos/*.prg`, cross-compiles `libmain.so` with the NDK (`android-arm64`, API level `ANDROID_API` from `versions.env`, arm64-v8a), copies SDL3 Java from FetchContent, and runs Gradle to produce `dist/android-arm64-static/bennugd64.apk`.

Install the debug APK on an arm64 device or emulator (Android 9+). The APK ships `hello.dcb` as `assets/main.dcb`. On first launch it is copied to app-specific external storage (`/sdcard/Android/data/org.bennugd.player/files/main.dcb`) only if that file is missing. To ship your own game, replace `assets/main.dcb` (and any extra files) in a copy of `ports/android/packaging/gradle/`, or drop `main.dcb` and assets into that `files/` directory after install:

```shell
adb push ports/shared/assets/demos/fire.dcb /sdcard/Android/data/org.bennugd.player/files/main.dcb
```

SDL3 is a shared `libSDL3.so` because `SDLActivity` loads it next to `libmain.so`. Modules are linked into `libmain.so`.
