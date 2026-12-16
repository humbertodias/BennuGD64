# shellcheck shell=bash
# Sourced by scripts/build.sh after loading versions.env.

IMAGE="bennugd64-${PLATFORM}"
DOCKER_PLATFORM=""
DOCKER_TARGET=""
DOCKER_BUILD_ARGS=()
DOCKER_CMAKE_RUNNER=(cmake -E env --unset=CC --unset=CXX --unset=CFLAGS --unset=CXXFLAGS cmake)
DOCKER_CMAKE_ARGS=()

case "${PLATFORM}" in
  android|dreamcast|pandora|ps2|ps3|ps4|psp|switch|wii|xbox|xbox360|zeebo)
    DOCKER_PLATFORM=linux/amd64
    ;;
esac

case "${PLATFORM}" in
  linux) DOCKER_TARGET=linux ;;
  android)
    DOCKER_BUILD_ARGS=(
      "ANDROID_NDK_VERSION=${ANDROID_NDK_VERSION}"
      "ANDROID_CMDLINE_TOOLS=${ANDROID_CMDLINE_TOOLS}"
      "ANDROID_COMPILE_SDK=${ANDROID_COMPILE_SDK}"
      "ANDROID_BUILD_TOOLS=${ANDROID_BUILD_TOOLS}"
      "GRADLE_VERSION=${GRADLE_VERSION}"
    )
    ;;
  macos|ios|tvos)
    DOCKER_CMAKE_RUNNER=(bash /src/ports/shared/scripts/sdk-cmake.sh osxcross)
    DOCKER_BUILD_ARGS=(
      "MACOSX_SDK=${MACOSX_SDK}"
      "MACOSX_SDK_SHA256=${MACOSX_SDK_SHA256}"
      "OSX_VERSION_MIN=${OSXCROSS_OSX_VERSION_MIN}"
      "CMAKE_VERSION=${CMAKE_VERSION}"
    )
    if [[ "${PLATFORM}" != macos ]]; then
      DOCKER_BUILD_ARGS+=(
        "IPHONEOS_SDK_NAME=${IPHONEOS_SDK_NAME}"
        "IPHONEOS_SDK_REPO=${IPHONEOS_SDK_REPO}"
        "IPHONEOS_SDK_REF=${IPHONEOS_SDK_REF}"
      )
    fi
    ;;
  ps4)
    DOCKER_BUILD_ARGS=(
      "OO_PS4_TOOLCHAIN_VERSION=${OO_PS4_TOOLCHAIN_VERSION}"
      "OO_PS4_TOOLCHAIN_ASSET=${OO_PS4_TOOLCHAIN_ASSET}"
    )
    ;;
  ps5) DOCKER_BUILD_ARGS=("PS5_PAYLOAD_SDK_VERSION=${PS5_PAYLOAD_SDK_VERSION}") ;;
  wasm)
    DOCKER_BUILD_ARGS=("EMSCRIPTEN_VERSION=${EMSCRIPTEN_VERSION}")
    DOCKER_CMAKE_RUNNER=(bash /src/ports/shared/scripts/sdk-cmake.sh emscripten)
    DOCKER_CMAKE_ARGS=(-DCONFIGURE_WRAPPER=emcmake "-DCONFIGURE_OPTIONS=-DCMAKE_BUILD_TYPE=${BUILD_TYPE:-Release}")
    ;;
esac

configure_apple_sdk() {
  case "${PLATFORM}:$1" in
    ios:device) SDK_ENV=IPHONEOS_SDK; SDK_PATH=/opt/apple/iPhoneOS.sdk ;;
    ios:simulator) SDK_ENV=IPHONESIMULATOR_SDK; SDK_PATH=/opt/apple/iPhoneSimulator.sdk ;;
    tvos:device) SDK_ENV=APPLETVOS_SDK; SDK_PATH=/opt/apple/AppleTVOS.sdk ;;
    tvos:simulator) SDK_ENV=APPLETVSIMULATOR_SDK; SDK_PATH=/opt/apple/AppleTVSimulator.sdk ;;
  esac
}
