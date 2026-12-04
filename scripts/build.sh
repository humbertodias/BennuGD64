#!/usr/bin/env bash
# Build artifacts in a toolchain image (CMake presets + CTest).
#
#   bash scripts/build.sh
#   bash scripts/build.sh linux shared
#   bash scripts/build.sh linux libretro
#   bash scripts/build.sh windows
#   bash scripts/build.sh windows libretro
#   bash scripts/build.sh wasm
#   bash scripts/build.sh android
#   bash scripts/build.sh switch
#   bash scripts/build.sh dreamcast
#   bash scripts/build.sh psp
#   bash scripts/build.sh vita
#   bash scripts/build.sh tvos
#   bash scripts/build.sh tvos simulator
#   bash scripts/build.sh ios
#   bash scripts/build.sh ios simulator
#   bash scripts/build.sh ps2
#   bash scripts/build.sh ps3
#   bash scripts/build.sh ps4
#   bash scripts/build.sh ps5
#   bash scripts/build.sh xbox
#   bash scripts/build.sh xbox360
#   bash scripts/build.sh pandora
#   bash scripts/build.sh zeebo
#   bash scripts/build.sh wii
#   bash scripts/build.sh macos
#   bash scripts/build.sh macos arm64
#   bash scripts/build.sh macos arm64 shared
#   bash scripts/build.sh linux shell
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "${ROOT}"

USAGE="usage: $0 linux|windows [static|shared|libretro|shell]
       $0 wasm [libretro|shell]
       $0 android [libretro|shell]
       $0 switch [libretro|shell]
       $0 dreamcast [libretro|shell]
       $0 psp [libretro|shell]
       $0 vita [libretro|shell]
       $0 tvos [device|simulator] [libretro|shell]
       $0 ios [device|simulator] [libretro|shell]
       $0 ps2 [libretro|shell]
       $0 ps3 [libretro|shell]
       $0 ps4 [libretro|shell]
       $0 ps5 [libretro|shell]
       $0 xbox [libretro|shell]
       $0 xbox360 [libretro|shell]
       $0 pandora [libretro|shell]
       $0 zeebo [libretro|shell]
       $0 wii [libretro|shell]
       $0 macos [x86_64|arm64] [static|shared|libretro|shell]"

if [[ -f "${ROOT}/versions.env" ]]; then
  set -a
  # shellcheck disable=SC1091
  source "${ROOT}/versions.env"
  set +a
fi

PLATFORM="${1:-linux}"
SECOND="${2:-}"
if [[ "${PLATFORM}" == *-* && -z "${SECOND}" ]]; then
  SECOND="${PLATFORM#*-}"
  PLATFORM="${PLATFORM%%-*}"
fi
SECOND="${SECOND:-static}"
case "${PLATFORM}" in
  linux|windows|wasm|android|switch|dreamcast|psp|vita|tvos|ios|ps2|ps3|ps4|ps5|xbox|xbox360|pandora|zeebo|wii|macos) ;;
  *)
    echo "${USAGE}" >&2
    exit 1
    ;;
esac

APPLE_SIM=0
if [[ "${PLATFORM}" == "tvos" || "${PLATFORM}" == "ios" ]] && [[ "${SECOND}" == "simulator" ]]; then
  APPLE_SIM=1
fi
NATIVE_APPLE_SIM=0
if [[ "${APPLE_SIM}" == "1" && "$(uname -s)" == "Darwin" ]]; then
  NATIVE_APPLE_SIM=1
fi

if [[ "${NATIVE_APPLE_SIM}" != "1" ]] && ! command -v docker >/dev/null 2>&1; then
  echo "Docker is required (https://docs.docker.com/get-docker/)." >&2
  exit 1
fi

IMAGE="bennugd64-${PLATFORM}"

if [[ "${SKIP_DOCKER_BUILD:-}" != "1" && "${NATIVE_APPLE_SIM}" != "1" ]]; then
  if [[ "${PLATFORM}" == "wasm" ]]; then
    docker build \
      --build-arg EMSCRIPTEN_VERSION="${EMSCRIPTEN_VERSION:-6.0.6}" \
      -t bennugd64-wasm \
      -f docker/Dockerfile.wasm \
      docker/
  elif [[ "${PLATFORM}" == "linux" ]]; then
    docker build --target linux -t bennugd64-linux -f docker/Dockerfile.linux docker/
  elif [[ "${PLATFORM}" == "android" ]]; then
    docker build \
      --platform linux/amd64 \
      --build-arg ANDROID_NDK_VERSION="${ANDROID_NDK_VERSION:-27.0.12077973}" \
      --build-arg ANDROID_CMDLINE_TOOLS="${ANDROID_CMDLINE_TOOLS:-11076708}" \
      --build-arg ANDROID_COMPILE_SDK="${ANDROID_COMPILE_SDK:-34}" \
      --build-arg ANDROID_BUILD_TOOLS="${ANDROID_BUILD_TOOLS:-35.0.0}" \
      --build-arg GRADLE_VERSION="${GRADLE_VERSION:-8.12}" \
      -t bennugd64-android \
      -f docker/Dockerfile.android \
      docker/
  elif [[ "${PLATFORM}" == "switch" ]]; then
    docker build \
      --platform linux/amd64 \
      -t bennugd64-switch \
      -f docker/Dockerfile.switch \
      docker/
  elif [[ "${PLATFORM}" == "dreamcast" ]]; then
    docker build \
      --platform linux/amd64 \
      -t bennugd64-dreamcast \
      -f docker/Dockerfile.dreamcast \
      docker/
  elif [[ "${PLATFORM}" == "psp" ]]; then
    docker build \
      --platform linux/amd64 \
      -t bennugd64-psp \
      -f docker/Dockerfile.psp \
      docker/
  elif [[ "${PLATFORM}" == "vita" ]]; then
    docker build \
      -t bennugd64-vita \
      -f docker/Dockerfile.vita \
      docker/
  elif [[ "${PLATFORM}" == "ps2" ]]; then
    docker build \
      --platform linux/amd64 \
      -t bennugd64-ps2 \
      -f docker/Dockerfile.ps2 \
      docker/
  elif [[ "${PLATFORM}" == "ps3" ]]; then
    docker build \
      --platform linux/amd64 \
      -t bennugd64-ps3 \
      -f docker/Dockerfile.ps3 \
      docker/
  elif [[ "${PLATFORM}" == "ps4" ]]; then
    docker build \
      --platform linux/amd64 \
      --build-arg OO_PS4_TOOLCHAIN_VERSION="${OO_PS4_TOOLCHAIN_VERSION:-v0.5.4}" \
      --build-arg OO_PS4_TOOLCHAIN_ASSET="${OO_PS4_TOOLCHAIN_ASSET:-toolchain-llvm-18.tar.gz}" \
      -t bennugd64-ps4 \
      -f docker/Dockerfile.ps4 \
      docker/
  elif [[ "${PLATFORM}" == "ps5" ]]; then
    docker build \
      --build-arg PS5_PAYLOAD_SDK_VERSION="${PS5_PAYLOAD_SDK_VERSION:-v0.45}" \
      -t bennugd64-ps5 \
      -f docker/Dockerfile.ps5 \
      docker/
  elif [[ "${PLATFORM}" == "xbox" ]]; then
    docker build \
      --platform linux/amd64 \
      -t bennugd64-xbox \
      -f docker/Dockerfile.xbox \
      docker/
  elif [[ "${PLATFORM}" == "xbox360" ]]; then
    docker build \
      --platform linux/amd64 \
      -t bennugd64-xbox360 \
      -f docker/Dockerfile.xbox360 \
      docker/
  elif [[ "${PLATFORM}" == "pandora" ]]; then
    docker build \
      --platform linux/amd64 \
      -t bennugd64-pandora \
      -f docker/Dockerfile.pandora \
      docker/
  elif [[ "${PLATFORM}" == "zeebo" ]]; then
    docker build \
      --platform linux/amd64 \
      -t bennugd64-zeebo \
      -f docker/Dockerfile.zeebo \
      docker/
  elif [[ "${PLATFORM}" == "wii" ]]; then
    docker build \
      --platform linux/amd64 \
      -t bennugd64-wii \
      -f docker/Dockerfile.wii \
      docker/
  elif [[ "${PLATFORM}" == "macos" ]]; then
    docker build \
      --build-arg MACOSX_SDK="${MACOSX_SDK:-15.5}" \
      --build-arg MACOSX_SDK_SHA256="${MACOSX_SDK_SHA256:-c15cf0f3f17d714d1aa5a642da8e118db53d79429eb015771ba816aa7c6c1cbd}" \
      --build-arg OSX_VERSION_MIN="${OSXCROSS_OSX_VERSION_MIN:-11.0}" \
      --build-arg CMAKE_VERSION="${CMAKE_VERSION:-3.28.6}" \
      -t bennugd64-macos \
      -f docker/Dockerfile.macos \
      docker/
  elif [[ "${PLATFORM}" == "tvos" || "${PLATFORM}" == "ios" ]]; then
    docker build \
      --build-arg MACOSX_SDK="${MACOSX_SDK:-15.5}" \
      --build-arg MACOSX_SDK_SHA256="${MACOSX_SDK_SHA256:-c15cf0f3f17d714d1aa5a642da8e118db53d79429eb015771ba816aa7c6c1cbd}" \
      --build-arg OSX_VERSION_MIN="${OSXCROSS_OSX_VERSION_MIN:-11.0}" \
      --build-arg CMAKE_VERSION="${CMAKE_VERSION:-3.28.6}" \
      --build-arg IPHONEOS_SDK_NAME="${IPHONEOS_SDK_NAME:-iPhoneOS17.5.sdk}" \
      --build-arg IPHONEOS_SDK_REPO="${IPHONEOS_SDK_REPO:-https://github.com/xybp888/iOS-SDKs.git}" \
      --build-arg IPHONEOS_SDK_REF="${IPHONEOS_SDK_REF:-1b92ff4a8928f582876e1d388d1381c6a0c59eb9}" \
      -t "${IMAGE}" \
      -f "docker/Dockerfile.${PLATFORM}" \
      "${ROOT}"
  else
    docker build -t "${IMAGE}" -f "docker/Dockerfile.${PLATFORM}" docker/
  fi
fi

if [[ "${SECOND}" == "shell" ]]; then
  if [[ "${PLATFORM}" == "android" || "${PLATFORM}" == "switch" || "${PLATFORM}" == "dreamcast" || "${PLATFORM}" == "psp" || "${PLATFORM}" == "ps2" || "${PLATFORM}" == "ps3" || "${PLATFORM}" == "ps4" || "${PLATFORM}" == "xbox" || "${PLATFORM}" == "xbox360" || "${PLATFORM}" == "pandora" || "${PLATFORM}" == "zeebo" || "${PLATFORM}" == "wii" ]]; then
    exec docker run --platform linux/amd64 --rm -it \
      -v "${ROOT}:/src" \
      -w /src \
      -e HOME=/tmp \
      "${IMAGE}" bash
  fi
  exec docker run --rm -it \
    -v "${ROOT}:/src" \
    -w /src \
    -e HOME=/tmp \
    "${IMAGE}" bash
fi

if [[ -z "${BENNUGD_VERSION:-}" ]]; then
  BENNUGD_VERSION="$(git describe --tags --exact-match HEAD 2>/dev/null \
    || git describe --tags --always --dirty 2>/dev/null \
    || echo dev)"
fi

# FetchContent *-subbuild embeds the configure-time absolute path. A cache
# from the GitHub runner or a host configure will not work at /src in Docker.
scrub_fetchcontent() {
  local d="$1"
  [[ -d "${d}" ]] || return 0
  find "${d}" -mindepth 1 -maxdepth 1 -type d \
    \( -name '*-subbuild' -o -name '*-build' -o -name '*-tmp' \) \
    -exec rm -rf {} +
}

# GitHub archive tarball with retries (FetchContent's one-shot curl hits 429).
# Prefer a copy already fetched by another local/CI build of the same versions.
reuse_fetchcontent_src() {
  local dest="$1" name cand
  if [[ -f "${dest}/CMakeLists.txt" ]]; then
    return 0
  fi
  name="$(basename "${dest}")"
  for cand in \
    "${ROOT}/build-linux-static/_deps/${name}" \
    "${ROOT}/build-linux-shared/_deps/${name}" \
    "${ROOT}/build-windows-static/_deps/${name}" \
    "${ROOT}/build-windows-shared/_deps/${name}" \
    "${ROOT}/build-macos-x86_64-static/_deps/${name}" \
    "${ROOT}/build-macos-arm64-static/_deps/${name}" \
    "${ROOT}/build-android-arm64/_deps/${name}" \
    "${ROOT}/build-host/_deps/${name}" \
    "${ROOT}/build-psp-host/_deps/${name}" \
    "${ROOT}/build-vita-host/_deps/${name}" \
    "${ROOT}/build-tvos-host/_deps/${name}" \
    "${ROOT}/build-ios-host/_deps/${name}" \
    "${ROOT}/build-ps3-host/_deps/${name}" \
    "${ROOT}/build-ps4-host/_deps/${name}" \
    "${ROOT}/build-xbox-host/_deps/${name}" \
    "${ROOT}/build-xbox360-host/_deps/${name}" \
    "${ROOT}/build-pandora-host/_deps/${name}" \
    "${ROOT}/build-zeebo-host/_deps/${name}"
  do
    if [[ -f "${cand}/CMakeLists.txt" ]]; then
      echo "reuse: ${cand} -> ${dest}"
      rm -rf "${dest}"
      cp -a "${cand}" "${dest}"
      return 0
    fi
  done
  return 1
}

prefetch_github_archive() {
  local dest="$1" url="$2" tmp tarball top
  reuse_fetchcontent_src "${dest}" && return 0
  mkdir -p "$(dirname "${dest}")"
  tmp="$(mktemp -d "${TMPDIR:-/tmp}/bennugd-fetch.XXXXXX")"
  tarball="${tmp}/src.tgz"
  echo "prefetch: ${url}"
  curl -fsSL --retry 12 --retry-all-errors --retry-delay 5 -o "${tarball}" "${url}"
  tar -xzf "${tarball}" -C "${tmp}"
  top="$(find "${tmp}" -mindepth 1 -maxdepth 1 -type d | head -n 1)"
  rm -rf "${dest}"
  mv "${top}" "${dest}"
  rm -rf "${tmp}"
}

if [[ "${2:-}" == "libretro" || "${3:-}" == "libretro" || "${4:-}" == "libretro" ]]; then
  LIBRETRO_ARCH=""
  LIBRETRO_SIM=0
  for arg in "${2:-}" "${3:-}" "${4:-}"; do
    [[ -z "${arg}" || "${arg}" == "libretro" ]] && continue
    case "${arg}" in
      arm64|aarch64) LIBRETRO_ARCH="arm64" ;;
      x86_64|amd64) LIBRETRO_ARCH="x86_64" ;;
      simulator) LIBRETRO_SIM=1 ;;
      device|static|shared) ;;
      *)
        echo "${USAGE}" >&2
        exit 1
        ;;
    esac
  done
  DOCKER_RUN=(docker run --rm)
  case "${PLATFORM}" in
    android|switch|dreamcast|psp|ps2|ps3|ps4|xbox|xbox360|pandora|zeebo|wii)
      DOCKER_RUN+=(--platform linux/amd64)
      ;;
  esac
  case "${PLATFORM}" in
    linux)
      PRESET="libretro"
      BUILD_DIR="/src/build-libretro"
      STAGE="/src/dist/linux-libretro"
      ;;
    windows)
      PRESET="windows-libretro"
      BUILD_DIR="/src/build-windows-libretro"
      STAGE="/src/dist/windows-x86_64-libretro"
      ;;
    macos)
      LIBRETRO_ARCH="${LIBRETRO_ARCH:-x86_64}"
      PRESET="macos-${LIBRETRO_ARCH}-libretro"
      BUILD_DIR="/src/build-macos-${LIBRETRO_ARCH}-libretro"
      STAGE="/src/dist/macos-${LIBRETRO_ARCH}-libretro"
      ;;
    wasm)
      PRESET=""
      BUILD_DIR="/src/build-wasm-libretro"
      STAGE="/src/dist/web-wasm32-libretro"
      ;;
    android)
      PRESET="android-arm64-libretro"
      BUILD_DIR="/src/build-android-arm64-libretro"
      STAGE="/src/dist/android-arm64-libretro"
      ;;
    switch)
      PRESET="switch-aarch64-libretro"
      BUILD_DIR="/src/build-switch-aarch64-libretro"
      STAGE="/src/dist/switch-aarch64-libretro"
      ;;
    dreamcast)
      PRESET="dreamcast-sh4-libretro"
      BUILD_DIR="/src/build-dreamcast-sh4-libretro"
      STAGE="/src/dist/dreamcast-sh4-libretro"
      ;;
    psp)
      PRESET="psp-mips-libretro"
      BUILD_DIR="/src/build-psp-mips-libretro"
      STAGE="/src/dist/psp-mips-libretro"
      ;;
    vita)
      PRESET="vita-arm-libretro"
      BUILD_DIR="/src/build-vita-arm-libretro"
      STAGE="/src/dist/vita-arm-libretro"
      ;;
    tvos)
      if [[ "${LIBRETRO_SIM}" == "1" ]]; then
        PRESET="tvos-simulator-arm64-libretro"
        BUILD_DIR="/src/build-tvos-simulator-arm64-libretro"
        STAGE="/src/dist/tvos-simulator-arm64-libretro"
      else
        PRESET="tvos-arm64-libretro"
        BUILD_DIR="/src/build-tvos-arm64-libretro"
        STAGE="/src/dist/tvos-arm64-libretro"
      fi
      ;;
    ios)
      if [[ "${LIBRETRO_SIM}" == "1" ]]; then
        PRESET="ios-simulator-arm64-libretro"
        BUILD_DIR="/src/build-ios-simulator-arm64-libretro"
        STAGE="/src/dist/ios-simulator-arm64-libretro"
      else
        PRESET="ios-arm64-libretro"
        BUILD_DIR="/src/build-ios-arm64-libretro"
        STAGE="/src/dist/ios-arm64-libretro"
      fi
      ;;
    ps2)
      PRESET="ps2-mips-libretro"
      BUILD_DIR="/src/build-ps2-mips-libretro"
      STAGE="/src/dist/ps2-mips-libretro"
      ;;
    ps3)
      PRESET="ps3-ppu-libretro"
      BUILD_DIR="/src/build-ps3-ppu-libretro"
      STAGE="/src/dist/ps3-ppu-libretro"
      ;;
    ps4)
      PRESET="ps4-x86_64-libretro"
      BUILD_DIR="/src/build-ps4-x86_64-libretro"
      STAGE="/src/dist/ps4-x86_64-libretro"
      ;;
    ps5)
      PRESET="ps5-x86_64-libretro"
      BUILD_DIR="/src/build-ps5-x86_64-libretro"
      STAGE="/src/dist/ps5-x86_64-libretro"
      ;;
    xbox)
      PRESET="xbox-i386-libretro"
      BUILD_DIR="/src/build-xbox-i386-libretro"
      STAGE="/src/dist/xbox-i386-libretro"
      ;;
    xbox360)
      PRESET="xbox360-powerpc-libretro"
      BUILD_DIR="/src/build-xbox360-powerpc-libretro"
      STAGE="/src/dist/xbox360-powerpc-libretro"
      ;;
    pandora)
      PRESET="pandora-arm-libretro"
      BUILD_DIR="/src/build-pandora-arm-libretro"
      STAGE="/src/dist/pandora-arm-libretro"
      ;;
    zeebo)
      PRESET="zeebo-arm-libretro"
      BUILD_DIR="/src/build-zeebo-arm-libretro"
      STAGE="/src/dist/zeebo-arm-libretro"
      ;;
    wii)
      PRESET="wii-powerpc-libretro"
      BUILD_DIR="/src/build-wii-powerpc-libretro"
      STAGE="/src/dist/wii-powerpc-libretro"
      ;;
    *)
      echo "${USAGE}" >&2
      exit 1
      ;;
  esac
  echo "image: ${IMAGE}"
  echo "preset: ${PRESET:-wasm-libretro (emcmake)}"
  echo "version: ${BENNUGD_VERSION}"
  rm -f "${ROOT}/${BUILD_DIR#/src/}/CMakeCache.txt"
  rm -rf "${ROOT}/${BUILD_DIR#/src/}/CMakeFiles"
  scrub_fetchcontent "${ROOT}/${BUILD_DIR#/src/}/_deps"
  STAGE_HOST="${ROOT}/${STAGE#/src/}"
  mkdir -p "${STAGE_HOST}" 2>/dev/null || true
  LIBRETRO_DOCKER_USER=()
  # Xbox static (and similar) create dist/ as root; -u then cannot mkdir siblings.
  if [[ -d "${STAGE_HOST}" && -w "${STAGE_HOST}" ]]; then
    LIBRETRO_DOCKER_USER=(-u "$(id -u):$(id -g)")
  fi
  TVOS_SDK_ENV=()
  if [[ "${PLATFORM}" == "tvos" ]]; then
    if [[ "${LIBRETRO_SIM}" == "1" ]]; then
      TVOS_SDK_ENV=(-e APPLETVSIMULATOR_SDK=/opt/apple/AppleTVSimulator.sdk -e CROSS_SDKROOT=/opt/apple/AppleTVSimulator.sdk -e SDKROOT=/opt/apple/AppleTVSimulator.sdk)
    else
      TVOS_SDK_ENV=(-e APPLETVOS_SDK=/opt/apple/AppleTVOS.sdk -e CROSS_SDKROOT=/opt/apple/AppleTVOS.sdk -e SDKROOT=/opt/apple/AppleTVOS.sdk)
    fi
  elif [[ "${PLATFORM}" == "ios" ]]; then
    if [[ "${LIBRETRO_SIM}" == "1" ]]; then
      TVOS_SDK_ENV=(-e IPHONESIMULATOR_SDK=/opt/apple/iPhoneSimulator.sdk -e CROSS_SDKROOT=/opt/apple/iPhoneSimulator.sdk -e SDKROOT=/opt/apple/iPhoneSimulator.sdk)
    else
      TVOS_SDK_ENV=(-e IPHONEOS_SDK=/opt/apple/iPhoneOS.sdk -e CROSS_SDKROOT=/opt/apple/iPhoneOS.sdk -e SDKROOT=/opt/apple/iPhoneOS.sdk)
    fi
  fi
  "${DOCKER_RUN[@]}" \
    "${LIBRETRO_DOCKER_USER[@]}" \
    -v "${ROOT}:/src" \
    -w /src \
    -e HOME=/tmp \
    -e BENNUGD_VERSION="${BENNUGD_VERSION}" \
    -e BUILD_TYPE="${BUILD_TYPE:-Release}" \
    -e ZLIB_VERSION="${ZLIB_VERSION:-1.3.1}" \
    -e LIBPNG_VERSION="${LIBPNG_VERSION:-1.6.47}" \
    -e SDL3_REF="${SDL3_REF:-release-3.4.14}" \
    -e SDL3_SWITCH_REF="${SDL3_SWITCH_REF:-switch-sdl-3.4}" \
    -e SDL3_MIXER_REF="${SDL3_MIXER_REF:-release-3.2.4}" \
    -e ANDROID_API="${ANDROID_API:-28}" \
    -e PRESET="${PRESET}" \
    -e BUILD_DIR="${BUILD_DIR}" \
    -e STAGE="${STAGE}" \
    -e PLATFORM="${PLATFORM}" \
    "${TVOS_SDK_ENV[@]}" \
    "${IMAGE}" \
    bash -c 'set -euo pipefail
      unset CC CXX CFLAGS CXXFLAGS 2>/dev/null || true
      COMMON=(
        -DBENNUGD_VERSION="${BENNUGD_VERSION}"
        -DBENNUGD_ZLIB_VERSION="${ZLIB_VERSION}"
        -DBENNUGD_LIBPNG_VERSION="${LIBPNG_VERSION}"
        -DBENNUGD_SDL3_REF="${SDL3_REF}"
        -DBENNUGD_SDL3_MIXER_REF="${SDL3_MIXER_REF}"
      )
      if [[ "${PLATFORM}" == "switch" ]]; then
        COMMON+=(-DBENNUGD_SDL3_SWITCH_REF="${SDL3_SWITCH_REF}")
      fi
      if [[ "${PLATFORM}" == "wasm" ]]; then
        set +eu
        # shellcheck disable=SC1091
        source "${EMSDK}/emsdk_env.sh"
        set -euo pipefail
        export EM_CACHE="${HOME}/emscripten-cache"
        mkdir -p "${EM_CACHE}"
        emcmake cmake -S /src -B "${BUILD_DIR}" -G Ninja \
          -DCMAKE_BUILD_TYPE="${BUILD_TYPE}" \
          -DUSE_LIBDES=ON \
          -DBENNUGD_BUNDLE_DEPS=ON \
          -DSTATIC_MODULES=ON \
          -DINTERPRETER_ONLY=ON \
          -DBENNUGD_LIBRETRO=ON \
          "${COMMON[@]}"
        cmake --build "${BUILD_DIR}"
        cmake --install "${BUILD_DIR}" --prefix "${STAGE}"
        exit 0
      fi
      if command -v osxcross-conf >/dev/null; then
        eval "$(osxcross-conf)"
        export OSXCROSS_TARGET_DIR="${OSXCROSS_TARGET_DIR:-/opt/osxcross/target}"
        unset MACOSX_DEPLOYMENT_TARGET || true
        unset OSX_VERSION_MIN || true
        if [[ -n "${CROSS_SDKROOT:-}" ]]; then
          export SDKROOT="${CROSS_SDKROOT}"
        fi
      fi
      if [[ "${PLATFORM}" == "android" ]]; then
        test -n "${ANDROID_NDK:-}"
        COMMON+=(-DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM="android-${ANDROID_API}" -DANDROID_STL=c++_shared)
      fi
      cmake --preset "${PRESET}" "${COMMON[@]}"
      cmake --build --preset "${PRESET}"
      mkdir -p "${STAGE}"
      cmake --install "${BUILD_DIR}" --prefix "${STAGE}"
      CORE=""
      for cand in \
        "${BUILD_DIR}/bennugd_libretro.so" \
        "${BUILD_DIR}/bennugd_libretro.dll" \
        "${BUILD_DIR}/bennugd_libretro.dylib" \
        "${BUILD_DIR}/bennugd_libretro.a" \
        "${BUILD_DIR}/bennugd_libretro.lib"
      do
        if [[ -f "${cand}" ]]; then
          CORE="${cand}"
          break
        fi
      done
      if [[ -z "${CORE}" ]]; then
        CORE="$(find "${BUILD_DIR}" \( \
          -name bennugd_libretro.so -o -name bennugd_libretro.dll \
          -o -name bennugd_libretro.dylib -o -name bennugd_libretro.a \
          -o -name bennugd_libretro.lib \) ! -path '*/CMakeFiles/*' | head -n 1 || true)"
      fi
      test -n "${CORE}"
      test -s "${CORE}"
      cp -f "${CORE}" "${STAGE}/"
      cp -f /src/platforms/libretro/bennugd_libretro.info "${STAGE}/"
      bash /src/scripts/generate-install-md.sh \
        "bennugd64-${BENNUGD_VERSION}-$(basename "${STAGE}")" "${STAGE}"
      test -s "${STAGE}/$(basename "${CORE}")"
      test -s "${STAGE}/INSTALL.md"
      if [[ "${PLATFORM}" == "macos" ]]; then
        bash /src/scripts/macos/codesign.sh "${STAGE}"
      fi
    '
  exit 0
fi

if [[ "${PLATFORM}" == "tvos" || "${PLATFORM}" == "ios" ]]; then
  case "${SECOND}" in
    static|shared|device|"") ;;
    simulator)
      if [[ "$(uname -s)" == "Darwin" ]]; then
      if ! command -v cmake >/dev/null 2>&1 || ! xcrun --find xcodebuild >/dev/null 2>&1; then
        echo "cmake and Xcode are required for ${PLATFORM} Simulator builds." >&2
        exit 1
      fi
      HOST_PRESET="${PLATFORM}-host"
      SIM_PRESET="${PLATFORM}-simulator"
      HOST_BUILD="${ROOT}/build-${PLATFORM}-host"
      SIM_BUILD="${ROOT}/build-${PLATFORM}-simulator"
      STAGE="${ROOT}/dist/${PLATFORM}-simulator-arm64-static"
      CONTENTS="${ROOT}/platforms/${PLATFORM}/contents"
      echo "preset: ${HOST_PRESET} + ${SIM_PRESET} (Xcode, not Docker)"
      echo "version: ${BENNUGD_VERSION}"
      rm -f "${HOST_BUILD}/CMakeCache.txt"
      rm -rf "${HOST_BUILD}/CMakeFiles"
      rm -f "${SIM_BUILD}/CMakeCache.txt"
      rm -rf "${SIM_BUILD}/CMakeFiles"
      scrub_fetchcontent "${HOST_BUILD}/_deps"
      scrub_fetchcontent "${SIM_BUILD}/_deps"
      COMMON=(
        -DBENNUGD_VERSION="${BENNUGD_VERSION}"
        -DBENNUGD_ZLIB_VERSION="${ZLIB_VERSION:-1.3.1}"
        -DBENNUGD_LIBPNG_VERSION="${LIBPNG_VERSION:-1.6.47}"
        -DBENNUGD_SDL3_REF="${SDL3_REF:-release-3.4.14}"
        -DBENNUGD_SDL3_MIXER_REF="${SDL3_MIXER_REF:-release-3.2.4}"
      )
      if [[ -n "${BENNUGD_BUNDLE_IDENTIFIER:-}" ]]; then
        COMMON+=(-DBENNUGD_BUNDLE_IDENTIFIER="${BENNUGD_BUNDLE_IDENTIFIER}")
      fi
      if [[ -n "${BENNUGD_BUNDLE_NAME:-}" ]]; then
        COMMON+=(-DBENNUGD_BUNDLE_NAME="${BENNUGD_BUNDLE_NAME}")
      fi
      cmake --preset "${HOST_PRESET}" "${COMMON[@]}"
      cmake --build --preset "${HOST_PRESET}"
      BGDC="${HOST_BUILD}/core/bgdc/src/bgdc"
      test -x "${BGDC}"
      "${ROOT}/scripts/compile-web-demos.sh" "${BGDC}"
      mkdir -p "${CONTENTS}"
      cp "${ROOT}/platforms/web/demo/hello.dcb" "${CONTENTS}/main.dcb"
      cmake --preset "${SIM_PRESET}" "${COMMON[@]}"
      cmake --build --preset "${SIM_PRESET}"
      mkdir -p "${STAGE}"
      cmake --install "${SIM_BUILD}" --prefix "${STAGE}" --config Debug
      if [[ ! -f "${STAGE}/bgdi.app/bgdi" ]]; then
        APP=""
        for cand in \
          "${SIM_BUILD}/core/bgdi/src/Debug-appletvsimulator/bgdi.app" \
          "${SIM_BUILD}/core/bgdi/src/Debug-iphonesimulator/bgdi.app" \
          "${SIM_BUILD}/core/bgdi/src/Debug/bgdi.app"
        do
          if [[ -d "${cand}" ]]; then
            APP="${cand}"
            break
          fi
        done
        if [[ -z "${APP}" ]]; then
          APP="$(find "${SIM_BUILD}/core/bgdi" -name bgdi.app -type d | grep -v /CMakeFiles/ | head -n 1 || true)"
        fi
        test -n "${APP}"
        rm -rf "${STAGE}/bgdi.app"
        cp -R "${APP}" "${STAGE}/"
      fi
      test -d "${STAGE}/bgdi.app"
      test -f "${STAGE}/bgdi.app/bgdi"
      chmod +x "${STAGE}/bgdi.app/bgdi"
      test -s "${STAGE}/bgdi.app/main.dcb"
      cp "${ROOT}/scripts/apple/sim-install.sh" "${STAGE}/sim-install.sh"
      chmod +x "${STAGE}/sim-install.sh"
      echo "Install ${STAGE}/bgdi.app in the ${PLATFORM} Simulator."
      echo "If it opens and dies: bash scripts/apple/sim-install.sh ${STAGE}/bgdi.app"
      echo "dist/${PLATFORM}-arm64-static/bgdi.app is a device binary and will not run there."
      exit 0
      fi
      ;;
    *)
      echo "${USAGE}" >&2
      exit 1
      ;;
  esac
  HOST_PRESET="${PLATFORM}-host"
  CROSS_PRESET="${PLATFORM}-arm64"
  HOST_BUILD="/src/build-${PLATFORM}-host"
  CROSS_BUILD="/src/build-${PLATFORM}-arm64"
  STAGE="/src/dist/${PLATFORM}-arm64-static"
  CONTENTS="/src/platforms/${PLATFORM}/contents"
  SDK_ENV="APPLETVOS_SDK"
  SDK_PATH="/opt/apple/AppleTVOS.sdk"
  if [[ "${PLATFORM}" == "ios" ]]; then
    SDK_ENV="IPHONEOS_SDK"
    SDK_PATH="/opt/apple/iPhoneOS.sdk"
  fi
  if [[ "${SECOND}" == "simulator" ]]; then
    CROSS_PRESET="${PLATFORM}-simulator-arm64"
    CROSS_BUILD="/src/build-${PLATFORM}-simulator-arm64"
    STAGE="/src/dist/${PLATFORM}-simulator-arm64-static"
    SDK_ENV="APPLETVSIMULATOR_SDK"
    SDK_PATH="/opt/apple/AppleTVSimulator.sdk"
    if [[ "${PLATFORM}" == "ios" ]]; then
      SDK_ENV="IPHONESIMULATOR_SDK"
      SDK_PATH="/opt/apple/iPhoneSimulator.sdk"
    fi
  fi
  echo "image: ${IMAGE}"
  echo "preset: ${HOST_PRESET} + ${CROSS_PRESET}"
  echo "version: ${BENNUGD_VERSION}"
  # Host configure on macOS stores /Users/... in the cache; Docker mounts the
  # repo at /src (same as macos/wasm).
  rm -f "${ROOT}/build-${PLATFORM}-host/CMakeCache.txt"
  rm -rf "${ROOT}/build-${PLATFORM}-host/CMakeFiles"
  rm -f "${ROOT}/${CROSS_BUILD#/src/}/CMakeCache.txt"
  rm -rf "${ROOT}/${CROSS_BUILD#/src/}/CMakeFiles"
  scrub_fetchcontent "${ROOT}/build-${PLATFORM}-host/_deps"
  scrub_fetchcontent "${ROOT}/${CROSS_BUILD#/src/}/_deps"
  docker run --rm \
    -u "$(id -u):$(id -g)" \
    -v "${ROOT}:/src" \
    -w /src \
    -e HOME=/tmp \
    -e BENNUGD_VERSION="${BENNUGD_VERSION}" \
    -e ZLIB_VERSION="${ZLIB_VERSION:-1.3.1}" \
    -e LIBPNG_VERSION="${LIBPNG_VERSION:-1.6.47}" \
    -e SDL3_REF="${SDL3_REF:-release-3.4.14}" \
    -e SDL3_MIXER_REF="${SDL3_MIXER_REF:-release-3.2.4}" \
    -e BENNUGD_BUNDLE_IDENTIFIER="${BENNUGD_BUNDLE_IDENTIFIER:-}" \
    -e BENNUGD_BUNDLE_NAME="${BENNUGD_BUNDLE_NAME:-}" \
    -e HOST_PRESET="${HOST_PRESET}" \
    -e CROSS_PRESET="${CROSS_PRESET}" \
    -e HOST_BUILD="${HOST_BUILD}" \
    -e CROSS_BUILD="${CROSS_BUILD}" \
    -e STAGE="${STAGE}" \
    -e CONTENTS="${CONTENTS}" \
    -e "${SDK_ENV}=${SDK_PATH}" \
    -e CROSS_SDKROOT="${SDK_PATH}" \
    -e SDKROOT="${SDK_PATH}" \
    "${IMAGE}" \
    bash -c 'set -euo pipefail
      unset CC CXX CFLAGS CXXFLAGS
      COMMON=(
        -DBENNUGD_VERSION="${BENNUGD_VERSION}"
        -DBENNUGD_ZLIB_VERSION="${ZLIB_VERSION}"
        -DBENNUGD_LIBPNG_VERSION="${LIBPNG_VERSION}"
        -DBENNUGD_SDL3_REF="${SDL3_REF}"
        -DBENNUGD_SDL3_MIXER_REF="${SDL3_MIXER_REF}"
      )
      if [[ -n "${BENNUGD_BUNDLE_IDENTIFIER:-}" ]]; then
        COMMON+=(-DBENNUGD_BUNDLE_IDENTIFIER="${BENNUGD_BUNDLE_IDENTIFIER}")
      fi
      if [[ -n "${BENNUGD_BUNDLE_NAME:-}" ]]; then
        COMMON+=(-DBENNUGD_BUNDLE_NAME="${BENNUGD_BUNDLE_NAME}")
      fi
      cmake --preset "${HOST_PRESET}" "${COMMON[@]}"
      cmake --build --preset "${HOST_PRESET}"
      BGDC="${HOST_BUILD}/core/bgdc/src/bgdc"
      test -x "${BGDC}"
      /src/scripts/compile-web-demos.sh "${BGDC}"
      mkdir -p "${CONTENTS}"
      cp /src/platforms/web/demo/hello.dcb "${CONTENTS}/main.dcb"
      if command -v osxcross-conf >/dev/null; then
        eval "$(osxcross-conf)"
      fi
      export OSXCROSS_TARGET_DIR="${OSXCROSS_TARGET_DIR:-/opt/osxcross/target}"
      unset MACOSX_DEPLOYMENT_TARGET || true
      unset OSX_VERSION_MIN || true
      export SDKROOT="${CROSS_SDKROOT:-${SDKROOT:-}}"
      cmake --preset "${CROSS_PRESET}" "${COMMON[@]}"
      cmake --build --preset "${CROSS_PRESET}"
      mkdir -p "${STAGE}"
      cmake --install "${CROSS_BUILD}" --prefix "${STAGE}"
      if [[ ! -d "${STAGE}/bgdi.app" ]]; then
        APP=""
        for cand in \
          "${CROSS_BUILD}/core/bgdi/src/bgdi.app" \
          "${CROSS_BUILD}/core/bgdi/src/Release/bgdi.app"
        do
          if [[ -d "${cand}" ]]; then
            APP="${cand}"
            break
          fi
        done
        if [[ -z "${APP}" ]]; then
          APP="$(find "${CROSS_BUILD}/core/bgdi" -name bgdi.app -type d | grep -v /CMakeFiles/ | head -n 1 || true)"
        fi
        test -n "${APP}"
        cp -R "${APP}" "${STAGE}/"
      fi
      test -d "${STAGE}/bgdi.app"
      test -f "${STAGE}/bgdi.app/bgdi"
      chmod +x "${STAGE}/bgdi.app/bgdi"
      test -s "${STAGE}/bgdi.app/main.dcb"
      if [[ "${STAGE}" == *simulator* ]]; then
        cp /src/scripts/apple/sim-install.sh "${STAGE}/sim-install.sh"
        chmod +x "${STAGE}/sim-install.sh"
      fi
    '
  test -d "${ROOT}/${STAGE#/src/}/bgdi.app"
  if [[ "${SECOND}" == "simulator" ]]; then
    echo "Simulator .app: ${STAGE#/src/}/bgdi.app (osxcross). On a Mac: bash sim-install.sh (in the extracted folder)."
  else
    echo "Device .app: dist/${PLATFORM}-arm64-static/bgdi.app (sign on a Mac)."
    echo "That binary is appletvos/iphoneos — it will not run in Simulator."
    echo "For Simulator: bash scripts/build.sh ${PLATFORM} simulator"
  fi
  exit 0
fi

if [[ "${PLATFORM}" == "wasm" ]]; then
  echo "image: ${IMAGE}"
  echo "preset: wasm-host + emcmake + wasi"
  echo "version: ${BENNUGD_VERSION}"
  scrub_fetchcontent "${ROOT}/build-host/_deps"
  docker run --rm \
    -u "$(id -u):$(id -g)" \
    -v "${ROOT}:/src" \
    -w /src \
    -e HOME=/tmp \
    -e BENNUGD_VERSION="${BENNUGD_VERSION}" \
    -e BUILD_TYPE="${BUILD_TYPE:-Release}" \
    -e ZLIB_VERSION="${ZLIB_VERSION:-1.3.1}" \
    -e LIBPNG_VERSION="${LIBPNG_VERSION:-1.6.47}" \
    -e SDL3_REF="${SDL3_REF:-release-3.4.14}" \
    -e SDL3_MIXER_REF="${SDL3_MIXER_REF:-release-3.2.4}" \
    -e WASI_SDK_VERSION="${WASI_SDK_VERSION:-33}" \
    -e WASI_SDK_VERSION_FULL="${WASI_SDK_VERSION_FULL:-33.0}" \
    "${IMAGE}" \
    bash -c 'set -euo pipefail
      set +eu
      # shellcheck disable=SC1091
      source "${EMSDK}/emsdk_env.sh"
      set -euo pipefail
      unset CC CXX CFLAGS CXXFLAGS
      export EM_CACHE="${HOME}/emscripten-cache"
      mkdir -p "${EM_CACHE}"
      HOST_BUILD=/src/build-host
      WASM_BUILD=/src/build-wasm
      STAGE=/src/dist/web-wasm32-static
      FETCH_DIR="${HOST_BUILD}/_deps"
      COMMON=(
        -DBENNUGD_VERSION="${BENNUGD_VERSION}"
        -DBENNUGD_ZLIB_VERSION="${ZLIB_VERSION}"
        -DBENNUGD_LIBPNG_VERSION="${LIBPNG_VERSION}"
        -DBENNUGD_SDL3_REF="${SDL3_REF}"
        -DBENNUGD_SDL3_MIXER_REF="${SDL3_MIXER_REF}"
      )
      emcc -v
      cmake --preset wasm-host \
        "${COMMON[@]}" \
        -DFETCHCONTENT_BASE_DIR="${FETCH_DIR}"
      cmake --build --preset wasm-host
      /src/scripts/compile-web-demos.sh "${HOST_BUILD}/core/bgdc/src/bgdc"
      # Drop a cache from a previous EMSDK layout (/opt/emsdk vs /emsdk).
      rm -f "${WASM_BUILD}/CMakeCache.txt"
      rm -rf "${WASM_BUILD}/CMakeFiles"
      emcmake cmake -S /src -B "${WASM_BUILD}" -G Ninja \
        -DCMAKE_BUILD_TYPE="${BUILD_TYPE}" \
        -DUSE_LIBDES=ON \
        -DBENNUGD_BUNDLE_DEPS=ON \
        -DSTATIC_MODULES=ON \
        -DINTERPRETER_ONLY=ON \
        "${COMMON[@]}" \
        -DFETCHCONTENT_BASE_DIR="${WASM_BUILD}/_deps" \
        -DFETCHCONTENT_SOURCE_DIR_ZLIB="${FETCH_DIR}/zlib-src"
      cmake --build "${WASM_BUILD}" --target bgdi
      unset CC CXX CFLAGS CXXFLAGS CMAKE_TOOLCHAIN_FILE
      # Drop a failed/wrong-arch cache (e.g. x86_64 wasi-sdk on arm64 OrbStack).
      rm -f /src/build-wasi/CMakeCache.txt
      rm -rf /src/build-wasi/CMakeFiles
      cmake --preset wasi \
        "${COMMON[@]}" \
        -DBENNUGD_WASI_SDK_VERSION="${WASI_SDK_VERSION:-33}" \
        -DBENNUGD_WASI_SDK_VERSION_FULL="${WASI_SDK_VERSION_FULL:-33.0}" \
        -DFETCHCONTENT_BASE_DIR=/src/build-wasi/_deps \
        -DFETCHCONTENT_SOURCE_DIR_ZLIB="${FETCH_DIR}/zlib-src"
      cmake --build --preset wasi
      SRC="${WASM_BUILD}/core/bgdi/src"
      mkdir -p "${STAGE}/ide" "${STAGE}/samples"
      cp "${SRC}/bgdi.html" "${STAGE}/index.html"
      cp "${SRC}/bgdi.html" "${SRC}/bgdi.js" "${SRC}/bgdi.wasm" "${SRC}/bgdi.data" "${STAGE}/"
      cp /src/build-wasi/core/bgdc/src/bgdc.wasm "${STAGE}/bgdc.wasm"
      cp -a /src/platforms/web/ide/. "${STAGE}/ide/"
      cp /src/platforms/web/demo/*.prg "${STAGE}/samples/"
      cp /src/README.md "${STAGE}/"
      cp "${WASM_BUILD}/BUILD_INFO.txt" "${STAGE}/"
      cp "${SRC}/bgdi.wasm.map" "${STAGE}/" 2>/dev/null || true
      cp "${SRC}/bgdi.js.map" "${STAGE}/" 2>/dev/null || true
      test -s "${STAGE}/index.html"
      test -s "${STAGE}/bgdi.html"
      test -s "${STAGE}/bgdi.js"
      test -s "${STAGE}/bgdi.wasm"
      test -s "${STAGE}/bgdi.data"
      test -s "${STAGE}/bgdc.wasm"
      test -s "${STAGE}/ide/index.html"
      test -s "${STAGE}/samples/hello.prg"
    '
  exit 0
fi

if [[ "${PLATFORM}" == "android" ]]; then
  echo "image: ${IMAGE}"
  echo "preset: android-host + android-arm64"
  echo "version: ${BENNUGD_VERSION}"
  scrub_fetchcontent "${ROOT}/build-android-host/_deps"
  scrub_fetchcontent "${ROOT}/build-android-arm64/_deps"
  docker run --platform linux/amd64 --rm \
    -u "$(id -u):$(id -g)" \
    -v "${ROOT}:/src" \
    -w /src \
    -e HOME=/tmp \
    -e GRADLE_USER_HOME=/src/build-android-gradle \
    -e ANDROID_USER_HOME=/tmp/android \
    -e BENNUGD_VERSION="${BENNUGD_VERSION}" \
    -e BUILD_TYPE="${BUILD_TYPE:-Release}" \
    -e ZLIB_VERSION="${ZLIB_VERSION:-1.3.1}" \
    -e LIBPNG_VERSION="${LIBPNG_VERSION:-1.6.47}" \
    -e SDL3_REF="${SDL3_REF:-release-3.4.14}" \
    -e SDL3_MIXER_REF="${SDL3_MIXER_REF:-release-3.2.4}" \
    -e ANDROID_API="${ANDROID_API:-28}" \
    "${IMAGE}" \
    bash -c 'set -euo pipefail
      HOST_BUILD=/src/build-android-host
      NDK_BUILD=/src/build-android-arm64
      APK_WORK=/src/build-android-apk
      STAGE=/src/dist/android-arm64-static
      FETCH_DIR="${HOST_BUILD}/_deps"
      JNI="${APK_WORK}/app/src/main/jniLibs/arm64-v8a"
      COMMON=(
        -DBENNUGD_VERSION="${BENNUGD_VERSION}"
        -DBENNUGD_ZLIB_VERSION="${ZLIB_VERSION}"
        -DBENNUGD_LIBPNG_VERSION="${LIBPNG_VERSION}"
        -DBENNUGD_SDL3_REF="${SDL3_REF}"
        -DBENNUGD_SDL3_MIXER_REF="${SDL3_MIXER_REF}"
      )
      cmake --preset android-host "${COMMON[@]}"
      cmake --build --preset android-host
      /src/scripts/compile-web-demos.sh "${HOST_BUILD}/core/bgdc/src/bgdc"
      test -n "${ANDROID_NDK:-}"
      test -f "${ANDROID_NDK}/build/cmake/android.toolchain.cmake"
      cmake --preset android-arm64 \
        "${COMMON[@]}" \
        -DANDROID_ABI=arm64-v8a \
        -DANDROID_PLATFORM="android-${ANDROID_API}" \
        -DANDROID_STL=c++_shared \
        -DFETCHCONTENT_SOURCE_DIR_ZLIB="${FETCH_DIR}/zlib-src"
      cmake --build --preset android-arm64
      rm -rf "${APK_WORK}"
      mkdir -p "${APK_WORK}" "${JNI}" "${APK_WORK}/app/src/main/assets" "${STAGE}"
      cp -a /src/platforms/android/. "${APK_WORK}/"
      rm -rf "${APK_WORK}/.gradle" "${APK_WORK}/app/build" "${APK_WORK}/build"
      JAVA_SRC="${NDK_BUILD}/_deps/sdl3-src/android-project/app/src/main/java"
      test -d "${JAVA_SRC}"
      mkdir -p "${APK_WORK}/app/src/main"
      cp -a "${JAVA_SRC}" "${APK_WORK}/app/src/main/"
      mkdir -p "${JNI}"
      copy_jni() {
        local name="$1" required="${2:-1}" search="${3:-${NDK_BUILD}}" f="" cand
        for cand in \
          "${search}/${name}" \
          "${search}/src/${name}" \
          "${search}/lib/${name}"
        do
          if [[ -e "${cand}" ]]; then
            f="${cand}"
            break
          fi
        done
        if [[ -z "${f}" ]]; then
          f="$(find "${search}" \( -type f -o -type l \) -name "${name}" | grep -v /CMakeFiles/ | head -n 1 || true)"
        fi
        if [[ -z "${f}" ]]; then
          if [[ "${required}" == "1" ]]; then
            echo "missing ${name} under ${search}" >&2
            exit 1
          fi
          return 0
        fi
        cp -L "${f}" "${JNI}/"
      }
      copy_jni libmain.so 1 "${NDK_BUILD}/core/bgdi"
      copy_jni libSDL3.so 1 "${NDK_BUILD}/_deps/sdl3-build"
      copy_jni libhidapi.so 0 "${NDK_BUILD}/_deps/sdl3-build"
      CXX_SO=""
      PREBUILT=""
      for host in linux-x86_64 linux-aarch64; do
        if [[ -d "${ANDROID_NDK}/toolchains/llvm/prebuilt/${host}" ]]; then
          PREBUILT="${ANDROID_NDK}/toolchains/llvm/prebuilt/${host}"
          break
        fi
      done
      if [[ -z "${PREBUILT}" ]]; then
        echo "missing NDK llvm prebuilt under ${ANDROID_NDK}/toolchains/llvm/prebuilt" >&2
        exit 1
      fi
      for cand in \
        "${PREBUILT}/sysroot/usr/lib/aarch64-linux-android/libc++_shared.so" \
        "${PREBUILT}/sysroot/usr/lib/aarch64-linux-android/${ANDROID_API}/libc++_shared.so"
      do
        if [[ -f "${cand}" ]]; then
          CXX_SO="${cand}"
          break
        fi
      done
      if [[ -z "${CXX_SO}" ]]; then
        echo "missing libc++_shared.so in ${PREBUILT}" >&2
        exit 1
      fi
      cp -L "${CXX_SO}" "${JNI}/"
      mkdir -p "${APK_WORK}/app/src/main/assets"
      cp /src/platforms/web/demo/*.dcb "${APK_WORK}/app/src/main/assets/"
      cp /src/platforms/web/demo/hello.dcb "${APK_WORK}/app/src/main/assets/main.dcb"
      printf "sdk.dir=%s\n" "${ANDROID_HOME}" > "${APK_WORK}/local.properties"
      mkdir -p "${GRADLE_USER_HOME}" "${HOME}" "${ANDROID_USER_HOME:-/tmp/android}"
      ( cd "${APK_WORK}" && gradle --no-daemon --no-watch-fs assembleDebug )
      APK="$(echo "${APK_WORK}"/app/build/outputs/apk/debug/*.apk)"
      test -s "${APK}"
      cmake --install "${NDK_BUILD}" --prefix "${STAGE}"
      cp "${APK}" "${STAGE}/bennugd64.apk"
      cp "${JNI}/"* "${STAGE}/" 2>/dev/null || true
      test -s "${STAGE}/bennugd64.apk"
      test -s "${STAGE}/libmain.so"
    '
  exit 0
fi

if [[ "${PLATFORM}" == "switch" ]]; then
  echo "image: ${IMAGE}"
  echo "preset: switch-host + switch-aarch64"
  echo "version: ${BENNUGD_VERSION}"
  scrub_fetchcontent "${ROOT}/build-switch-host/_deps"
  scrub_fetchcontent "${ROOT}/build-switch-aarch64/_deps"
  docker run --platform linux/amd64 --rm \
    -u "$(id -u):$(id -g)" \
    -v "${ROOT}:/src" \
    -w /src \
    -e HOME=/tmp \
    -e BENNUGD_VERSION="${BENNUGD_VERSION}" \
    -e BUILD_TYPE="${BUILD_TYPE:-Release}" \
    -e ZLIB_VERSION="${ZLIB_VERSION:-1.3.1}" \
    -e LIBPNG_VERSION="${LIBPNG_VERSION:-1.6.47}" \
    -e SDL3_REF="${SDL3_REF:-release-3.4.14}" \
    -e SDL3_SWITCH_REF="${SDL3_SWITCH_REF:-switch-sdl-3.4}" \
    -e SDL3_MIXER_REF="${SDL3_MIXER_REF:-release-3.2.4}" \
    "${IMAGE}" \
    bash -c 'set -euo pipefail
      unset CC CXX CFLAGS CXXFLAGS
      test -n "${DEVKITPRO:-}"
      test -f "${DEVKITPRO}/libnx/switch.specs"
      HOST_BUILD=/src/build-switch-host
      NX_BUILD=/src/build-switch-aarch64
      ROMFS=/src/build-switch-romfs
      STAGE=/src/dist/switch-aarch64-static
      FETCH_DIR="${HOST_BUILD}/_deps"
      COMMON=(
        -DBENNUGD_VERSION="${BENNUGD_VERSION}"
        -DBENNUGD_ZLIB_VERSION="${ZLIB_VERSION}"
        -DBENNUGD_LIBPNG_VERSION="${LIBPNG_VERSION}"
        -DBENNUGD_SDL3_REF="${SDL3_REF}"
        -DBENNUGD_SDL3_SWITCH_REF="${SDL3_SWITCH_REF}"
        -DBENNUGD_SDL3_MIXER_REF="${SDL3_MIXER_REF}"
      )
      cmake --preset switch-host "${COMMON[@]}"
      cmake --build --preset switch-host
      /src/scripts/compile-web-demos.sh "${HOST_BUILD}/core/bgdc/src/bgdc"
      cmake --preset switch-aarch64 \
        "${COMMON[@]}" \
        -DFETCHCONTENT_SOURCE_DIR_ZLIB="${FETCH_DIR}/zlib-src"
      cmake --build --preset switch-aarch64
      ELF=""
      for cand in \
        "${NX_BUILD}/core/bgdi/src/bgdi.elf" \
        "${NX_BUILD}/core/bgdi/src/bgdi"
      do
        if [[ -f "${cand}" ]]; then
          ELF="${cand}"
          break
        fi
      done
      if [[ -z "${ELF}" ]]; then
        ELF="$(find "${NX_BUILD}/core/bgdi" \( -type f -o -type l \) \( -name bgdi.elf -o -name bgdi \) | grep -v /CMakeFiles/ | head -n 1 || true)"
      fi
      test -n "${ELF}"
      test -s "${ELF}"
      rm -rf "${ROMFS}"
      mkdir -p "${ROMFS}" "${STAGE}"
      cp /src/platforms/web/demo/*.dcb "${ROMFS}/"
      cp /src/platforms/web/demo/hello.dcb "${ROMFS}/main.dcb"
      cp /src/platforms/switch/key2joy.cfg "${ROMFS}/key2joy.cfg"
      NACP="${NX_BUILD}/bennugd64.nacp"
      NRO="${STAGE}/bennugd64.nro"
      nacptool --create "BennuGD64" "BennuGD64" "${BENNUGD_VERSION}" "${NACP}"
      ELF2NRO=(elf2nro "${ELF}" "${NRO}" --nacp="${NACP}" --romfsdir="${ROMFS}")
      if [[ -f "${DEVKITPRO}/libnx/default_icon.jpg" ]]; then
        ELF2NRO+=(--icon="${DEVKITPRO}/libnx/default_icon.jpg")
      fi
      "${ELF2NRO[@]}"
      cmake --install "${NX_BUILD}" --prefix "${STAGE}"
      cp "${ELF}" "${STAGE}/bgdi.elf"
      cp "${ROMFS}/key2joy.cfg" "${STAGE}/key2joy.cfg"
      cp /src/scripts/switch/repack.py "${STAGE}/repack.py"
      test -s "${STAGE}/bennugd64.nro"
      test -s "${STAGE}/bgdi.elf"
      test -s "${STAGE}/key2joy.cfg"
      test -s "${STAGE}/repack.py"
    '
  exit 0
fi

if [[ "${PLATFORM}" == "dreamcast" ]]; then
  echo "image: ${IMAGE}"
  echo "preset: dreamcast-host + dreamcast-sh4"
  echo "version: ${BENNUGD_VERSION}"
  scrub_fetchcontent "${ROOT}/build-dreamcast-host/_deps"
  scrub_fetchcontent "${ROOT}/build-dreamcast-sh4/_deps"
  docker run --platform linux/amd64 --rm \
    -u "$(id -u):$(id -g)" \
    -v "${ROOT}:/src" \
    -w /src \
    -e HOME=/tmp \
    -e BENNUGD_VERSION="${BENNUGD_VERSION}" \
    -e BUILD_TYPE="${BUILD_TYPE:-Release}" \
    -e ZLIB_VERSION="${ZLIB_VERSION:-1.3.1}" \
    -e LIBPNG_VERSION="${LIBPNG_VERSION:-1.6.47}" \
    -e SDL3_REF="${SDL3_REF:-release-3.4.14}" \
    -e SDL3_DREAMCAST_REF="${SDL3_DREAMCAST_REF:-dreamcastSDL3}" \
    -e SDL3_MIXER_REF="${SDL3_MIXER_REF:-release-3.2.4}" \
    "${IMAGE}" \
    bash -c 'set -euo pipefail
      unset CC CXX CFLAGS CXXFLAGS
      test -n "${KOS_BASE:-}"
      test -x "${KOS_BASE}/utils/build_wrappers/kos-cc" \
        -o -x "${KOS_BASE}/utils/gnu_wrappers/kos-cc"
      HOST_BUILD=/src/build-dreamcast-host
      DC_BUILD=/src/build-dreamcast-sh4
      ISODIR=/src/build-dreamcast-iso
      STAGE=/src/dist/dreamcast-sh4-static
      FETCH_DIR="${HOST_BUILD}/_deps"
      COMMON=(
        -DBENNUGD_VERSION="${BENNUGD_VERSION}"
        -DBENNUGD_ZLIB_VERSION="${ZLIB_VERSION}"
        -DBENNUGD_LIBPNG_VERSION="${LIBPNG_VERSION}"
        -DBENNUGD_SDL3_REF="${SDL3_REF}"
        -DBENNUGD_SDL3_DREAMCAST_REF="${SDL3_DREAMCAST_REF}"
        -DBENNUGD_SDL3_MIXER_REF="${SDL3_MIXER_REF}"
      )
      cmake --preset dreamcast-host "${COMMON[@]}"
      cmake --build --preset dreamcast-host
      /src/scripts/compile-web-demos.sh "${HOST_BUILD}/core/bgdc/src/bgdc"
      cmake --preset dreamcast-sh4 \
        "${COMMON[@]}" \
        -DFETCHCONTENT_SOURCE_DIR_ZLIB="${FETCH_DIR}/zlib-src"
      cmake --build --preset dreamcast-sh4
      ELF=""
      for cand in \
        "${DC_BUILD}/core/bgdi/src/bgdi.elf" \
        "${DC_BUILD}/core/bgdi/src/bgdi"
      do
        if [[ -f "${cand}" ]]; then
          ELF="${cand}"
          break
        fi
      done
      if [[ -z "${ELF}" ]]; then
        ELF="$(find "${DC_BUILD}/core/bgdi" \( -type f -o -type l \) \( -name bgdi.elf -o -name bgdi \) | grep -v /CMakeFiles/ | head -n 1 || true)"
      fi
      test -n "${ELF}"
      test -s "${ELF}"
      rm -rf "${ISODIR}"
      mkdir -p "${ISODIR}" "${STAGE}"
      cp /src/platforms/web/demo/*.dcb "${ISODIR}/"
      cp /src/platforms/web/demo/hello.dcb "${ISODIR}/main.dcb"
      CDI="${STAGE}/bennugd64.cdi"
      MKDCDISC="$(command -v mkdcdisc || true)"
      if [[ -z "${MKDCDISC}" ]]; then
        for cand in /opt/toolchains/dc/bin/mkdcdisc /usr/bin/mkdcdisc; do
          if [[ -x "${cand}" ]]; then
            MKDCDISC="${cand}"
            break
          fi
        done
      fi
      test -n "${MKDCDISC}"
      "${MKDCDISC}" -n "BennuGD64" -a "BennuGD64" -N -e "${ELF}" -D "${ISODIR}" -o "${CDI}"
      cmake --install "${DC_BUILD}" --prefix "${STAGE}"
      cp "${ELF}" "${STAGE}/bgdi.elf"
      cp "${ISODIR}/"* "${STAGE}/" 2>/dev/null || true
      test -s "${STAGE}/bennugd64.cdi"
      test -s "${STAGE}/bgdi.elf"
    '
  exit 0
fi

if [[ "${PLATFORM}" == "psp" ]]; then
  echo "image: ${IMAGE}"
  echo "preset: psp-host + psp-mips"
  echo "version: ${BENNUGD_VERSION}"
  scrub_fetchcontent "${ROOT}/build-psp-host/_deps"
  scrub_fetchcontent "${ROOT}/build-psp-mips/_deps"
  docker run --platform linux/amd64 --rm \
    -u "$(id -u):$(id -g)" \
    -v "${ROOT}:/src" \
    -w /src \
    -e HOME=/tmp \
    -e BENNUGD_VERSION="${BENNUGD_VERSION}" \
    -e BUILD_TYPE="${BUILD_TYPE:-Release}" \
    -e ZLIB_VERSION="${ZLIB_VERSION:-1.3.1}" \
    -e LIBPNG_VERSION="${LIBPNG_VERSION:-1.6.47}" \
    "${IMAGE}" \
    bash -c 'set -euo pipefail
      unset CC CXX CFLAGS CXXFLAGS
      test -n "${PSPDEV:-}"
      test -x "${PSPDEV}/bin/psp-gcc"
      test -x "${PSPDEV}/bin/pack-pbp"
      HOST_BUILD=/src/build-psp-host
      PSP_BUILD=/src/build-psp-mips
      GAMEDIR=/src/build-psp-game
      STAGE=/src/dist/psp-mips-static
      FETCH_DIR="${HOST_BUILD}/_deps"
      COMMON=(
        -DBENNUGD_VERSION="${BENNUGD_VERSION}"
        -DBENNUGD_ZLIB_VERSION="${ZLIB_VERSION}"
        -DBENNUGD_LIBPNG_VERSION="${LIBPNG_VERSION}"
      )
      cmake --preset psp-host "${COMMON[@]}"
      cmake --build --preset psp-host
      /src/scripts/compile-web-demos.sh "${HOST_BUILD}/core/bgdc/src/bgdc"
      cmake --preset psp-mips \
        "${COMMON[@]}" \
        -DFETCHCONTENT_SOURCE_DIR_ZLIB="${FETCH_DIR}/zlib-src"
      cmake --build --preset psp-mips
      ELF=""
      for cand in \
        "${PSP_BUILD}/core/bgdi/src/bgdi.elf" \
        "${PSP_BUILD}/core/bgdi/src/bgdi"
      do
        if [[ -f "${cand}" ]]; then
          ELF="${cand}"
          break
        fi
      done
      if [[ -z "${ELF}" ]]; then
        ELF="$(find "${PSP_BUILD}/core/bgdi" \( -type f -o -type l \) \( -name bgdi.elf -o -name bgdi \) | grep -v /CMakeFiles/ | head -n 1 || true)"
      fi
      test -n "${ELF}"
      test -s "${ELF}"
      rm -rf "${GAMEDIR}"
      mkdir -p "${GAMEDIR}" "${STAGE}"
      cp "${ELF}" "${GAMEDIR}/bgdi.elf"
      "${PSPDEV}/bin/psp-fixup-imports" "${GAMEDIR}/bgdi.elf"
      "${PSPDEV}/bin/mksfoex" -d MEMSIZE=1 -s "APP_VER=1.0" "BennuGD64" "${GAMEDIR}/PARAM.SFO"
      "${PSPDEV}/bin/pack-pbp" "${GAMEDIR}/EBOOT.PBP" "${GAMEDIR}/PARAM.SFO" \
        NULL NULL NULL NULL NULL "${GAMEDIR}/bgdi.elf" NULL
      cp /src/platforms/web/demo/*.dcb "${GAMEDIR}/"
      cp /src/platforms/web/demo/hello.dcb "${GAMEDIR}/main.dcb"
      cmake --install "${PSP_BUILD}" --prefix "${STAGE}"
      cp "${GAMEDIR}/EBOOT.PBP" "${GAMEDIR}/bgdi.elf" "${STAGE}/"
      cp "${GAMEDIR}/"* "${STAGE}/" 2>/dev/null || true
      test -s "${STAGE}/EBOOT.PBP"
      test -s "${STAGE}/bgdi.elf"
    '
  exit 0
fi

if [[ "${PLATFORM}" == "vita" ]]; then
  echo "image: ${IMAGE}"
  echo "preset: vita-host + vita-arm"
  echo "version: ${BENNUGD_VERSION}"
  scrub_fetchcontent "${ROOT}/build-vita-host/_deps"
  scrub_fetchcontent "${ROOT}/build-vita-arm/_deps"
  docker run --rm \
    -u "$(id -u):$(id -g)" \
    -v "${ROOT}:/src" \
    -w /src \
    -e HOME=/tmp \
    -e BENNUGD_VERSION="${BENNUGD_VERSION}" \
    -e BUILD_TYPE="${BUILD_TYPE:-Release}" \
    -e ZLIB_VERSION="${ZLIB_VERSION:-1.3.1}" \
    -e LIBPNG_VERSION="${LIBPNG_VERSION:-1.6.47}" \
    -e SDL3_REF="${SDL3_REF:-release-3.4.14}" \
    -e SDL3_MIXER_REF="${SDL3_MIXER_REF:-release-3.2.4}" \
    "${IMAGE}" \
    bash -c 'set -euo pipefail
      unset CC CXX CFLAGS CXXFLAGS
      test -n "${VITASDK:-}"
      test -x "${VITASDK}/bin/arm-vita-eabi-gcc"
      test -x "${VITASDK}/bin/vita-elf-create"
      test -x "${VITASDK}/bin/vita-make-fself"
      test -x "${VITASDK}/bin/vita-pack-vpk"
      test -x "${VITASDK}/bin/vita-mksfoex"
      HOST_BUILD=/src/build-vita-host
      VITA_BUILD=/src/build-vita-arm
      GAMEDIR=/src/build-vita-game
      STAGE=/src/dist/vita-arm-static
      FETCH_DIR="${HOST_BUILD}/_deps"
      COMMON=(
        -DBENNUGD_VERSION="${BENNUGD_VERSION}"
        -DBENNUGD_ZLIB_VERSION="${ZLIB_VERSION}"
        -DBENNUGD_LIBPNG_VERSION="${LIBPNG_VERSION}"
        -DBENNUGD_SDL3_REF="${SDL3_REF}"
        -DBENNUGD_SDL3_MIXER_REF="${SDL3_MIXER_REF}"
      )
      cmake --preset vita-host "${COMMON[@]}"
      cmake --build --preset vita-host
      /src/scripts/compile-web-demos.sh "${HOST_BUILD}/core/bgdc/src/bgdc"
      cmake --preset vita-arm \
        "${COMMON[@]}" \
        -DFETCHCONTENT_SOURCE_DIR_ZLIB="${FETCH_DIR}/zlib-src"
      cmake --build --preset vita-arm
      ELF=""
      for cand in \
        "${VITA_BUILD}/core/bgdi/src/bgdi" \
        "${VITA_BUILD}/core/bgdi/src/bgdi.elf"
      do
        if [[ -f "${cand}" ]]; then
          ELF="${cand}"
          break
        fi
      done
      if [[ -z "${ELF}" ]]; then
        ELF="$(find "${VITA_BUILD}/core/bgdi" \( -type f -o -type l \) \( -name bgdi -o -name bgdi.elf \) | grep -v /CMakeFiles/ | head -n 1 || true)"
      fi
      test -n "${ELF}"
      test -s "${ELF}"
      rm -rf "${GAMEDIR}"
      mkdir -p "${GAMEDIR}" "${STAGE}"
      cp "${ELF}" "${GAMEDIR}/bgdi.elf"
      "${VITASDK}/bin/vita-elf-create" "${GAMEDIR}/bgdi.elf" "${GAMEDIR}/bgdi.velf"
      "${VITASDK}/bin/vita-make-fself" -u "${GAMEDIR}/bgdi.velf" "${GAMEDIR}/eboot.bin"
      "${VITASDK}/bin/vita-mksfoex" -s TITLE_ID=BGDV00001 \
        -d PARENTAL_LEVEL=1 -d ATTRIBUTE2=12 \
        "BennuGD64" "${GAMEDIR}/param.sfo"
      cp /src/platforms/web/demo/*.dcb "${GAMEDIR}/"
      cp /src/platforms/web/demo/hello.dcb "${GAMEDIR}/main.dcb"
      cp /src/platforms/vita/key2joy.cfg "${GAMEDIR}/key2joy.cfg"
      (
        cd "${GAMEDIR}"
        "${VITASDK}/bin/vita-pack-vpk" -s param.sfo -b eboot.bin \
          -a main.dcb=main.dcb \
          -a key2joy.cfg=key2joy.cfg \
          "${STAGE}/bennugd64.vpk"
      )
      cmake --install "${VITA_BUILD}" --prefix "${STAGE}"
      cp "${GAMEDIR}/bgdi.elf" "${GAMEDIR}/eboot.bin" "${GAMEDIR}/main.dcb" "${STAGE}/"
      test -s "${STAGE}/bennugd64.vpk"
      test -s "${STAGE}/eboot.bin"
    '
  exit 0
fi

if [[ "${PLATFORM}" == "ps2" ]]; then
  echo "image: ${IMAGE}"
  echo "preset: ps2-host + ps2-mips"
  echo "version: ${BENNUGD_VERSION}"
  scrub_fetchcontent "${ROOT}/build-ps2-host/_deps"
  scrub_fetchcontent "${ROOT}/build-ps2-mips/_deps"
  docker run --platform linux/amd64 --rm \
    -u "$(id -u):$(id -g)" \
    -v "${ROOT}:/src" \
    -w /src \
    -e HOME=/tmp \
    -e BENNUGD_VERSION="${BENNUGD_VERSION}" \
    -e BUILD_TYPE="${BUILD_TYPE:-Release}" \
    -e ZLIB_VERSION="${ZLIB_VERSION:-1.3.1}" \
    -e LIBPNG_VERSION="${LIBPNG_VERSION:-1.6.47}" \
    -e SDL3_REF="${SDL3_REF:-release-3.4.14}" \
    -e SDL3_MIXER_REF="${SDL3_MIXER_REF:-release-3.2.4}" \
    "${IMAGE}" \
    bash -c 'set -euo pipefail
      unset CC CXX CFLAGS CXXFLAGS
      test -n "${PS2DEV:-}"
      test -n "${PS2SDK:-}"
      test -x "${PS2DEV}/ee/bin/mips64r5900el-ps2-elf-gcc" \
        -o -x "${PS2DEV}/ee/bin/ee-gcc"
      HOST_BUILD=/src/build-ps2-host
      PS2_BUILD=/src/build-ps2-mips
      STAGE=/src/dist/ps2-mips-static
      COMMON=(
        -DBENNUGD_VERSION="${BENNUGD_VERSION}"
        -DBENNUGD_ZLIB_VERSION="${ZLIB_VERSION}"
        -DBENNUGD_LIBPNG_VERSION="${LIBPNG_VERSION}"
        -DBENNUGD_SDL3_REF="${SDL3_REF}"
        -DBENNUGD_SDL3_MIXER_REF="${SDL3_MIXER_REF}"
      )
      cmake --preset ps2-host "${COMMON[@]}"
      cmake --build --preset ps2-host
      /src/scripts/compile-web-demos.sh "${HOST_BUILD}/core/bgdc/src/bgdc"
      # Drop a cache that used FetchContent zlib/libpng (conflicts with ps2sdk-ports).
      rm -f "${PS2_BUILD}/CMakeCache.txt"
      rm -rf "${PS2_BUILD}/CMakeFiles"
      cmake --preset ps2-mips "${COMMON[@]}"
      cmake --build --preset ps2-mips
      ELF=""
      for cand in \
        "${PS2_BUILD}/core/bgdi/src/bgdi.elf" \
        "${PS2_BUILD}/core/bgdi/src/bgdi"
      do
        if [[ -f "${cand}" ]]; then
          ELF="${cand}"
          break
        fi
      done
      if [[ -z "${ELF}" ]]; then
        ELF="$(find "${PS2_BUILD}/core/bgdi" \( -type f -o -type l \) \( -name bgdi.elf -o -name bgdi \) | grep -v /CMakeFiles/ | head -n 1 || true)"
      fi
      test -n "${ELF}"
      test -s "${ELF}"
      mkdir -p "${STAGE}"
      cmake --install "${PS2_BUILD}" --prefix "${STAGE}"
      cp "${ELF}" "${STAGE}/bgdi.elf"
      STRIP="${PS2DEV}/ee/bin/mips64r5900el-ps2-elf-strip"
      if [[ -x "${STRIP}" ]]; then
        "${STRIP}" "${STAGE}/bgdi.elf" || true
      fi
      cp /src/platforms/web/demo/*.dcb "${STAGE}/"
      cp /src/platforms/web/demo/hello.dcb "${STAGE}/main.dcb"
      cp /src/platforms/ps2/key2joy.cfg "${STAGE}/key2joy.cfg"
      cp /src/platforms/ps2/SYSTEM.CNF "${STAGE}/"
      ISODIR=/src/build-ps2-iso
      rm -rf "${ISODIR}"
      mkdir -p "${ISODIR}"
      cp "${STAGE}/SYSTEM.CNF" "${ISODIR}/SYSTEM.CNF"
      cp "${STAGE}/bgdi.elf" "${ISODIR}/BGDI.ELF"
      cp "${STAGE}/main.dcb" "${ISODIR}/MAIN.DCB"
      cp "${STAGE}/key2joy.cfg" "${ISODIR}/KEY2JOY.CFG"
      MKISO=""
      for cand in xorrisofs mkisofs genisoimage; do
        if command -v "${cand}" >/dev/null 2>&1; then
          MKISO="${cand}"
          break
        fi
      done
      if [[ -z "${MKISO}" ]] && command -v xorriso >/dev/null 2>&1; then
        MKISO="xorriso -as mkisofs"
      fi
      test -n "${MKISO}"
      # ISO 9660 level 1 + XA: SYSTEM.CNF / BGDI.ELF / MAIN.DCB. PCSX2 File→Open the .iso.
      if ! ${MKISO} -o "${STAGE}/bennugd64.iso" \
        -iso-level 1 \
        -xa \
        -sysid PLAYSTATION \
        -V BENNUGD64 \
        -A BennuGD64 \
        "${ISODIR}"
      then
        ${MKISO} -o "${STAGE}/bennugd64.iso" \
          -iso-level 1 \
          -sysid PLAYSTATION \
          -V BENNUGD64 \
          -A BennuGD64 \
          "${ISODIR}"
      fi
      test -s "${STAGE}/bgdi.elf"
      test -s "${STAGE}/main.dcb"
      test -s "${STAGE}/SYSTEM.CNF"
      test -s "${STAGE}/bennugd64.iso"
    '
  exit 0
fi

if [[ "${PLATFORM}" == "ps3" ]]; then
  echo "image: ${IMAGE}"
  echo "preset: ps3-host + ps3-ppu"
  echo "version: ${BENNUGD_VERSION}"
  scrub_fetchcontent "${ROOT}/build-ps3-host/_deps"
  scrub_fetchcontent "${ROOT}/build-ps3-ppu/_deps"
  docker run --platform linux/amd64 --rm \
    -u "$(id -u):$(id -g)" \
    -v "${ROOT}:/src" \
    -w /src \
    -e HOME=/tmp \
    -e BENNUGD_VERSION="${BENNUGD_VERSION}" \
    -e BUILD_TYPE="${BUILD_TYPE:-Release}" \
    -e ZLIB_VERSION="${ZLIB_VERSION:-1.3.1}" \
    -e LIBPNG_VERSION="${LIBPNG_VERSION:-1.6.47}" \
    -e SDL3_REF="${SDL3_REF:-release-3.4.14}" \
    -e SDL3_PS3_REF="${SDL3_PS3_REF:-ps3}" \
    -e SDL3_MIXER_REF="${SDL3_MIXER_REF:-release-3.2.4}" \
    "${IMAGE}" \
    bash -c 'set -euo pipefail
      unset CC CXX CFLAGS CXXFLAGS
      test -n "${PS3DEV:-}"
      test -x "${PS3DEV}/ppu/bin/powerpc64-ps3-elf-gcc" \
        -o -x "${PS3DEV}/ppu/bin/ppu-gcc"
      HOST_BUILD=/src/build-ps3-host
      PS3_BUILD=/src/build-ps3-ppu
      PKGDIR=/src/build-ps3-pkg
      STAGE=/src/dist/ps3-ppu-static
      FETCH_DIR="${HOST_BUILD}/_deps"
      GAME_TITLE=BennuGD64
      GAME_ID=BGD300001
      CONTENT_ID=UP0000-BGD300001_00-0000000000000000
      APPVERSION=01.00
      COMMON=(
        -DBENNUGD_VERSION="${BENNUGD_VERSION}"
        -DBENNUGD_ZLIB_VERSION="${ZLIB_VERSION}"
        -DBENNUGD_LIBPNG_VERSION="${LIBPNG_VERSION}"
        -DBENNUGD_SDL3_REF="${SDL3_REF}"
        -DBENNUGD_SDL3_PS3_REF="${SDL3_PS3_REF}"
        -DBENNUGD_SDL3_MIXER_REF="${SDL3_MIXER_REF}"
      )
      cmake --preset ps3-host "${COMMON[@]}"
      cmake --build --preset ps3-host
      /src/scripts/compile-web-demos.sh "${HOST_BUILD}/core/bgdc/src/bgdc"
      cmake --preset ps3-ppu \
        "${COMMON[@]}"
      cmake --build --preset ps3-ppu
      ELF=""
      for cand in \
        "${PS3_BUILD}/core/bgdi/src/bgdi.elf" \
        "${PS3_BUILD}/core/bgdi/src/bgdi"
      do
        if [[ -f "${cand}" ]]; then
          ELF="${cand}"
          break
        fi
      done
      if [[ -z "${ELF}" ]]; then
        ELF="$(find "${PS3_BUILD}/core/bgdi" \( -type f -o -type l \) \( -name bgdi.elf -o -name bgdi \) | grep -v /CMakeFiles/ | head -n 1 || true)"
      fi
      test -n "${ELF}"
      test -s "${ELF}"
      rm -rf "${PKGDIR}" "${STAGE}"
      mkdir -p "${PKGDIR}" "${STAGE}"
      cp "${ELF}" "${PKGDIR}/bgdi.elf"
      SPRXLINKER=""
      for cand in "${PS3DEV}/bin/sprxlinker" sprxlinker; do
        if command -v "${cand}" >/dev/null 2>&1 || [[ -x "${cand}" ]]; then
          SPRXLINKER="${cand}"
          break
        fi
      done
      test -n "${SPRXLINKER}"
      "${SPRXLINKER}" "${PKGDIR}/bgdi.elf"
      STRIP=""
      for cand in \
        "${PS3DEV}/ppu/bin/powerpc64-ps3-elf-strip" \
        "${PS3DEV}/bin/ppu-strip" \
        ppu-strip \
        powerpc64-ps3-elf-strip
      do
        if command -v "${cand}" >/dev/null 2>&1 || [[ -x "${cand}" ]]; then
          STRIP="${cand}"
          break
        fi
      done
      if [[ -n "${STRIP}" ]]; then
        "${STRIP}" --strip-debug "${PKGDIR}/bgdi.elf" -o "${PKGDIR}/bgdi.stripped.elf" \
          || "${STRIP}" "${PKGDIR}/bgdi.elf" -o "${PKGDIR}/bgdi.stripped.elf"
      else
        cp "${PKGDIR}/bgdi.elf" "${PKGDIR}/bgdi.stripped.elf"
      fi
      MAKE_SELF_NPDRM=""
      for cand in "${PS3DEV}/bin/make_self_npdrm" make_self_npdrm; do
        if command -v "${cand}" >/dev/null 2>&1 || [[ -x "${cand}" ]]; then
          MAKE_SELF_NPDRM="${cand}"
          break
        fi
      done
      test -n "${MAKE_SELF_NPDRM}"
      mkdir -p "${PKGDIR}/pkg/USRDIR"
      "${MAKE_SELF_NPDRM}" "${PKGDIR}/bgdi.stripped.elf" "${PKGDIR}/pkg/USRDIR/EBOOT.BIN" "${CONTENT_ID}"
      cp /src/platforms/web/demo/*.dcb "${PKGDIR}/pkg/USRDIR/"
      cp /src/platforms/web/demo/hello.dcb "${PKGDIR}/pkg/USRDIR/main.dcb"
      cp /src/platforms/ps3/key2joy.cfg "${PKGDIR}/pkg/USRDIR/key2joy.cfg"
      SFOXML=""
      for cand in /src/platforms/ps3/sfo.xml "${PS3DEV}/bin/sfo.xml"; do
        if [[ -f "${cand}" ]]; then
          SFOXML="${cand}"
          break
        fi
      done
      test -n "${SFOXML}"
      cp "${SFOXML}" "${PKGDIR}/sfo.xml"
      sed -i "s/01\\.00/${APPVERSION}/g" "${PKGDIR}/sfo.xml"
      SFO=""
      for cand in "${PS3DEV}/bin/sfo" "${PS3DEV}/bin/sfo.py" sfo sfo.py; do
        if command -v "${cand}" >/dev/null 2>&1 || [[ -x "${cand}" ]]; then
          SFO="${cand}"
          break
        fi
      done
      test -n "${SFO}"
      if [[ "${SFO}" == *.py ]]; then
        python3 "${SFO}" --title "${GAME_TITLE}" --appid "${GAME_ID}" -f "${PKGDIR}/sfo.xml" "${PKGDIR}/pkg/PARAM.SFO"
      else
        "${SFO}" --title "${GAME_TITLE}" --appid "${GAME_ID}" -f "${PKGDIR}/sfo.xml" "${PKGDIR}/pkg/PARAM.SFO"
      fi
      if [[ -f "${PS3DEV}/bin/ICON0.PNG" ]]; then
        cp "${PS3DEV}/bin/ICON0.PNG" "${PKGDIR}/pkg/ICON0.PNG"
      fi
      PKGTOOL=""
      for cand in "${PS3DEV}/bin/pkg" "${PS3DEV}/bin/pkg.py" pkg.py; do
        if command -v "${cand}" >/dev/null 2>&1 || [[ -x "${cand}" ]]; then
          PKGTOOL="${cand}"
          break
        fi
      done
      test -n "${PKGTOOL}"
      if [[ "${PKGTOOL}" == *.py ]]; then
        python3 "${PKGTOOL}" --contentid "${CONTENT_ID}" "${PKGDIR}/pkg/" "${STAGE}/bennugd64.pkg"
      else
        "${PKGTOOL}" --contentid "${CONTENT_ID}" "${PKGDIR}/pkg/" "${STAGE}/bennugd64.pkg"
      fi
      cmake --install "${PS3_BUILD}" --prefix "${STAGE}"
      cp "${PKGDIR}/bgdi.elf" "${PKGDIR}/pkg/USRDIR/EBOOT.BIN" "${PKGDIR}/pkg/USRDIR/main.dcb" "${STAGE}/"
      test -s "${STAGE}/bennugd64.pkg"
      test -s "${STAGE}/EBOOT.BIN"
      test -s "${STAGE}/bgdi.elf"
    '
  exit 0
fi

if [[ "${PLATFORM}" == "ps4" ]]; then
  echo "image: ${IMAGE}"
  echo "preset: ps4-host + ps4-x86_64"
  echo "version: ${BENNUGD_VERSION}"
  scrub_fetchcontent "${ROOT}/build-ps4-host/_deps"
  scrub_fetchcontent "${ROOT}/build-ps4-x86_64/_deps"
  docker run --platform linux/amd64 --rm \
    -u "$(id -u):$(id -g)" \
    -v "${ROOT}:/src" \
    -w /src \
    -e HOME=/tmp \
    -e DOTNET_SYSTEM_GLOBALIZATION_INVARIANT=1 \
    -e BENNUGD_VERSION="${BENNUGD_VERSION}" \
    -e BUILD_TYPE="${BUILD_TYPE:-Release}" \
    -e ZLIB_VERSION="${ZLIB_VERSION:-1.3.1}" \
    -e LIBPNG_VERSION="${LIBPNG_VERSION:-1.6.47}" \
    -e SDL3_REF="${SDL3_REF:-release-3.4.14}" \
    -e SDL3_MIXER_REF="${SDL3_MIXER_REF:-release-3.2.4}" \
    "${IMAGE}" \
    bash -c 'set -euo pipefail
      unset CC CXX CFLAGS CXXFLAGS
      test -n "${OO_PS4_TOOLCHAIN:-}"
      test -f "${OO_PS4_TOOLCHAIN}/link.x"
      test -x "$(command -v clang)"
      test -x "$(command -v ld.lld)"
      HOST_BUILD=/src/build-ps4-host
      PS4_BUILD=/src/build-ps4-x86_64
      PKGDIR=/src/build-ps4-pkg
      STAGE=/src/dist/ps4-x86_64-static
      # Keep PS4 IDs in one place; console install rejects mismatched
      # CONTENT_IDs (SCE_BGFT_ERROR_INVALID_CONTENTID).
      # platforms/ps4/pkg.env is documented alongside the PKG metadata.
      source /src/platforms/ps4/pkg.env
      GAME_TITLE="${TITLE}"
      GAME_ID="${TITLE_ID}"
      APPVERSION="${VERSION}"
      OO_BIN=""
      for cand in "${OO_PS4_TOOLCHAIN}/bin/linux" "${OO_PS4_TOOLCHAIN}/bin"; do
        if [[ -d "${cand}" ]]; then OO_BIN="${cand}"; break; fi
      done
      test -n "${OO_BIN}"
      CREATE_FSELF=""
      for cand in "${OO_BIN}/create-fself" create-fself; do
        if command -v "${cand}" >/dev/null 2>&1 || [[ -x "${cand}" ]]; then
          CREATE_FSELF="${cand}"
          break
        fi
      done
      test -n "${CREATE_FSELF}"
      PKGTOOL=""
      for cand in "${OO_BIN}/PkgTool.Core" PkgTool.Core; do
        if command -v "${cand}" >/dev/null 2>&1 || [[ -x "${cand}" ]]; then
          PKGTOOL="${cand}"
          break
        fi
      done
      test -n "${PKGTOOL}"
      CREATE_GP4=""
      for cand in "${OO_BIN}/create-gp4" create-gp4; do
        if command -v "${cand}" >/dev/null 2>&1 || [[ -x "${cand}" ]]; then
          CREATE_GP4="${cand}"
          break
        fi
      done
      test -n "${CREATE_GP4}"
      COMMON=(
        -DBENNUGD_VERSION="${BENNUGD_VERSION}"
        -DBENNUGD_ZLIB_VERSION="${ZLIB_VERSION}"
        -DBENNUGD_LIBPNG_VERSION="${LIBPNG_VERSION}"
        -DBENNUGD_SDL3_REF="${SDL3_REF}"
        -DBENNUGD_SDL3_MIXER_REF="${SDL3_MIXER_REF}"
      )
      cmake --preset ps4-host "${COMMON[@]}"
      cmake --build --preset ps4-host
      /src/scripts/compile-web-demos.sh "${HOST_BUILD}/core/bgdc/src/bgdc"
      cmake --preset ps4-x86_64 "${COMMON[@]}"
      cmake --build --preset ps4-x86_64
      ELF=""
      for cand in \
        "${PS4_BUILD}/core/bgdi/src/bgdi.elf" \
        "${PS4_BUILD}/core/bgdi/src/bgdi"
      do
        if [[ -f "${cand}" ]]; then
          ELF="${cand}"
          break
        fi
      done
      if [[ -z "${ELF}" ]]; then
        ELF="$(find "${PS4_BUILD}/core/bgdi" \( -type f -o -type l \) \( -name bgdi.elf -o -name bgdi \) | grep -v /CMakeFiles/ | head -n 1 || true)"
      fi
      test -n "${ELF}"
      test -s "${ELF}"
      rm -rf "${PKGDIR}" "${STAGE}"
      mkdir -p "${PKGDIR}/sce_sys/about" "${PKGDIR}/sce_module" "${STAGE}"
      cp "${ELF}" "${PKGDIR}/bgdi.elf"
      "${CREATE_FSELF}" -in="${PKGDIR}/bgdi.elf" -out="${PKGDIR}/bgdi.oelf" --eboot "${PKGDIR}/eboot.bin" --paid 0x3800000000000011
      test -s "${PKGDIR}/eboot.bin"
      cp /src/platforms/web/demo/*.dcb "${PKGDIR}/"
      cp /src/platforms/web/demo/hello.dcb "${PKGDIR}/main.dcb"
      cp /src/platforms/ps4/key2joy.cfg "${PKGDIR}/key2joy.cfg"
      for sample in \
        "${OO_PS4_TOOLCHAIN}/samples/hello_world" \
        "${OO_PS4_TOOLCHAIN}/samples/input"
      do
        if [[ -d "${sample}/sce_module" ]]; then
          cp -a "${sample}/sce_module/." "${PKGDIR}/sce_module/"
        fi
        if [[ -f "${sample}/sce_sys/about/right.sprx" ]]; then
          cp "${sample}/sce_sys/about/right.sprx" "${PKGDIR}/sce_sys/about/right.sprx"
        fi
      done
      for required_prx in libc.prx libSceFios2.prx; do
        if [[ ! -s "${PKGDIR}/sce_module/${required_prx}" ]]; then
          echo "PS4 packaging error: missing sce_module/${required_prx}" >&2
          exit 1
        fi
      done
      "${PKGTOOL}" sfo_new "${PKGDIR}/sce_sys/param.sfo"
      "${PKGTOOL}" sfo_setentry "${PKGDIR}/sce_sys/param.sfo" APP_TYPE --type Integer --maxsize 4 --value 1
      "${PKGTOOL}" sfo_setentry "${PKGDIR}/sce_sys/param.sfo" APP_VER --type Utf8 --maxsize 8 --value "${APPVERSION}"
      "${PKGTOOL}" sfo_setentry "${PKGDIR}/sce_sys/param.sfo" ATTRIBUTE --type Integer --maxsize 4 --value 0
      "${PKGTOOL}" sfo_setentry "${PKGDIR}/sce_sys/param.sfo" CATEGORY --type Utf8 --maxsize 4 --value gd
      "${PKGTOOL}" sfo_setentry "${PKGDIR}/sce_sys/param.sfo" CONTENT_ID --type Utf8 --maxsize 48 --value "${CONTENT_ID}"
      "${PKGTOOL}" sfo_setentry "${PKGDIR}/sce_sys/param.sfo" DOWNLOAD_DATA_SIZE --type Integer --maxsize 4 --value 0
      "${PKGTOOL}" sfo_setentry "${PKGDIR}/sce_sys/param.sfo" SYSTEM_VER --type Integer --maxsize 4 --value 0
      "${PKGTOOL}" sfo_setentry "${PKGDIR}/sce_sys/param.sfo" TITLE --type Utf8 --maxsize 128 --value "${GAME_TITLE}"
      "${PKGTOOL}" sfo_setentry "${PKGDIR}/sce_sys/param.sfo" TITLE_ID --type Utf8 --maxsize 12 --value "${GAME_ID}"
      "${PKGTOOL}" sfo_setentry "${PKGDIR}/sce_sys/param.sfo" VERSION --type Utf8 --maxsize 8 --value "${APPVERSION}"
      if [[ ! -f "${PKGDIR}/sce_sys/icon0.png" ]]; then
        python3 - <<'"'"'PY'"'"'
import struct, zlib, pathlib
path = pathlib.Path("/src/build-ps4-pkg/sce_sys/icon0.png")
path.parent.mkdir(parents=True, exist_ok=True)
def chunk(tag, data):
    return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xffffffff)
width = height = 512
rows = []
for y in range(height):
    row = bytearray([0])
    for x in range(width):
        band = 18 if ((x // 64) + (y // 64)) % 2 else 0
        row.extend((20 + band, 36 + band, 96 + band))
    rows.append(bytes(row))
raw = b"".join(rows)
png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b"")
path.write_bytes(png)
PY
      fi
      FILES=(eboot.bin sce_sys/param.sfo sce_sys/icon0.png main.dcb key2joy.cfg)
      if [[ -f "${PKGDIR}/sce_sys/about/right.sprx" ]]; then
        FILES+=(sce_sys/about/right.sprx)
      fi
      while IFS= read -r -d "" f; do
        FILES+=("${f#${PKGDIR}/}")
      done < <(find "${PKGDIR}/sce_module" -type f -print0 2>/dev/null || true)
      for dcb in "${PKGDIR}"/*.dcb; do
        base="$(basename "${dcb}")"
        if [[ "${base}" != "main.dcb" ]]; then
          FILES+=("${base}")
        fi
      done
      (
        cd "${PKGDIR}"
        "${CREATE_GP4}" -out pkg.gp4 --content-id="${CONTENT_ID}" --files "${FILES[*]}"
        "${PKGTOOL}" pkg_build pkg.gp4 .
      )
      PKG_OUT=""
      for cand in "${PKGDIR}/${CONTENT_ID}.pkg" "${PKGDIR}"/*.pkg; do
        if [[ -f "${cand}" ]]; then PKG_OUT="${cand}"; break; fi
      done
      test -n "${PKG_OUT}"
      cp "${PKG_OUT}" "${STAGE}/bennugd64.pkg"
      cmake --install "${PS4_BUILD}" --prefix "${STAGE}"
      cp "${PKGDIR}/bgdi.elf" "${PKGDIR}/eboot.bin" "${PKGDIR}/main.dcb" "${PKGDIR}/key2joy.cfg" "${STAGE}/"

      test -s "${STAGE}/bennugd64.pkg"
      test -s "${STAGE}/eboot.bin"
      test -s "${STAGE}/bgdi.elf"
    '
  exit 0
fi

if [[ "${PLATFORM}" == "ps5" ]]; then
  echo "image: ${IMAGE}"
  echo "preset: ps5-host + ps5-x86_64 (payload and native title)"
  echo "version: ${BENNUGD_VERSION}"
  for build_dir in build-ps5-host build-ps5-x86_64; do
    if ! grep -qx "CMAKE_HOME_DIRECTORY:INTERNAL=/src" "${ROOT}/${build_dir}/CMakeCache.txt" 2>/dev/null; then
      scrub_fetchcontent "${ROOT}/${build_dir}/_deps"
    fi
  done
  docker run --rm \
    -u "$(id -u):$(id -g)" \
    -v "${ROOT}:/src" \
    -w /src \
    -e HOME=/tmp \
    -e PS5_PAYLOAD_SDK=/opt/ps5-payload-sdk \
    -e BENNUGD_VERSION="${BENNUGD_VERSION}" \
    -e BUILD_TYPE="${BUILD_TYPE:-Release}" \
    -e ZLIB_VERSION="${ZLIB_VERSION:-1.3.1}" \
    -e LIBPNG_VERSION="${LIBPNG_VERSION:-1.6.47}" \
    -e SDL3_REF="${SDL3_REF:-release-3.4.14}" \
    -e SDL3_MIXER_REF="${SDL3_MIXER_REF:-release-3.2.4}" \
    "${IMAGE}" \
    bash -c 'set -euo pipefail
      unset CC CXX CFLAGS CXXFLAGS
      test -n "${PS5_PAYLOAD_SDK:-}"
      test -f "${PS5_PAYLOAD_SDK}/toolchain/prospero.cmake"
      test -x "${PS5_PAYLOAD_SDK}/bin/prospero-clang"
      HOST_BUILD=/src/build-ps5-host
      PS5_BUILD=/src/build-ps5-x86_64
      NATIVE_BUILD=/src/build-ps5-x86_64-native
      TITLEDIR=/src/build-ps5-title
      STAGE=/src/dist/ps5-x86_64-static
      # platforms/ps5/pkg.env is documented alongside the title metadata.
      source /src/platforms/ps5/pkg.env
      GAME_TITLE="${TITLE}"
      GAME_ID="${TITLE_ID}"
      APPVERSION="${VERSION}"
      COMMON=(
        -DBENNUGD_VERSION="${BENNUGD_VERSION}"
        -DBENNUGD_ZLIB_VERSION="${ZLIB_VERSION}"
        -DBENNUGD_LIBPNG_VERSION="${LIBPNG_VERSION}"
        -DBENNUGD_SDL3_REF="${SDL3_REF}"
        -DBENNUGD_SDL3_MIXER_REF="${SDL3_MIXER_REF}"
      )
      cmake --preset ps5-host "${COMMON[@]}"
      cmake --build --preset ps5-host
      /src/scripts/compile-web-demos.sh "${HOST_BUILD}/core/bgdc/src/bgdc"
      cmake --preset ps5-x86_64 "${COMMON[@]}" -DBENNUGD_PS5_NATIVE_TITLE=OFF
      cmake --build --preset ps5-x86_64
      cmake --preset ps5-x86_64 -B "${NATIVE_BUILD}" "${COMMON[@]}" \
        -DBENNUGD_PS5_NATIVE_TITLE=ON \
        -DFETCHCONTENT_SOURCE_DIR_ZLIB="${PS5_BUILD}/_deps/zlib-src" \
        -DFETCHCONTENT_SOURCE_DIR_LIBPNG="${PS5_BUILD}/_deps/libpng-src" \
        -DFETCHCONTENT_SOURCE_DIR_SDL3="${PS5_BUILD}/_deps/sdl3-src" \
        -DFETCHCONTENT_SOURCE_DIR_SDL3_MIXER="${PS5_BUILD}/_deps/sdl3_mixer-src"
      cmake --build "${NATIVE_BUILD}" --target bgdi_ps5_native
      NATIVE_EBOOT="${NATIVE_BUILD}/core/bgdi/src/eboot.bin"
      test -s "${NATIVE_EBOOT}"
      ELF=""
      for cand in \
        "${PS5_BUILD}/core/bgdi/src/bgdi.elf" \
        "${PS5_BUILD}/core/bgdi/src/bgdi"
      do
        if [[ -f "${cand}" ]]; then
          ELF="${cand}"
          break
        fi
      done
      if [[ -z "${ELF}" ]]; then
        ELF="$(find "${PS5_BUILD}/core/bgdi" \( -type f -o -type l \) \( -name bgdi.elf -o -name bgdi \) | grep -v /CMakeFiles/ | head -n 1 || true)"
      fi
      test -n "${ELF}"
      test -s "${ELF}"
      rm -rf "${TITLEDIR}"
      mkdir -p "${TITLEDIR}/sce_sys" "${TITLEDIR}/sce_module" "${TITLEDIR}/data"
      install -m 755 "${NATIVE_EBOOT}" "${TITLEDIR}/eboot.bin"
      cp /opt/ps5-native/libc.prx "${TITLEDIR}/sce_module/libc.prx"
      cp /opt/ps5-native/LICENSE "${TITLEDIR}/sce_module/libc.prx.LICENSE.txt"
      cp /src/platforms/web/demo/*.dcb "${TITLEDIR}/"
      cp "${TITLEDIR}/hello.dcb" "${TITLEDIR}/main.dcb"
      cp "${TITLEDIR}/main.dcb" "${TITLEDIR}/data/main.dcb"
      cp /src/platforms/ps5/key2joy.cfg "${TITLEDIR}/key2joy.cfg"
      cp /src/platforms/ps5/key2joy.cfg "${TITLEDIR}/data/key2joy.cfg"
      python3 - "${TITLEDIR}" "${NATIVE_BUILD}/bennugd64-ps5-title.zip" \
        "${GAME_ID}" "${FOLDER_TITLE_ID}" "${CONTENT_ID}" "${GAME_TITLE}" "${APPVERSION}" <<'"'"'PY'"'"'
import json
import pathlib
import struct
import sys
from zipfile import ZIP_DEFLATED, ZipFile
import zlib

directory, archive_path, title_id, folder_id, content_id, title, version = sys.argv[1:]
root = pathlib.Path(directory)
sce_sys = root / "sce_sys"
major, minor = map(int, version.split("."))
param = {
    "ageLevel": {"default": 0},
    "applicationCategoryType": 0,
    "applicationDrmType": "free",
    "attribute": 0,
    "conceptId": title_id[4:],
    "contentBadgeType": 1,
    "contentId": content_id,
    "contentVersion": f"{major:02d}.{minor:03d}.000",
    "downloadDataSize": 256,
    "gameIntent": {"permittedIntents": [{"intentType": "launchActivity"}]},
    "localizedParameters": {"defaultLanguage": "en-US", "en-US": {"titleName": title}},
    "masterVersion": version,
    "requiredSystemSoftwareVersion": "0x0000000000000000",
    "sdkVersion": "0x0000000000000000",
    "titleId": title_id,
}
(sce_sys / "param.json").write_text(json.dumps(param, indent=2) + "\n", encoding="utf-8")

def chunk(tag, data):
    return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xffffffff)
width = height = 512
rows = []
for y in range(height):
    row = bytearray([0])
    for x in range(width):
        band = 18 if ((x // 64) + (y // 64)) % 2 else 0
        row.extend((20 + band, 36 + band, 96 + band))
    rows.append(bytes(row))
raw = b"".join(rows)
png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b"")
(sce_sys / "icon0.png").write_bytes(png)

param.update(titleId=folder_id, conceptId=folder_id[4:],
             contentId=content_id.replace(title_id, folder_id, 1))
with ZipFile(archive_path, "w", compression=ZIP_DEFLATED) as archive:
    archive.writestr(f"{folder_id}/sce_sys/param.json", json.dumps(param, indent=2) + "\n")
    for filename in ("eboot.bin", "sce_sys/icon0.png", "sce_module/libc.prx",
                     "sce_module/libc.prx.LICENSE.txt", "data/main.dcb",
                     "key2joy.cfg", "data/key2joy.cfg"):
        archive.write(root / filename, f"{folder_id}/{filename}")
PY
      rm -rf "${STAGE}"
      mkdir -p "${STAGE}"
      cp "${NATIVE_BUILD}/bennugd64-ps5-title.zip" "${STAGE}/"
      cmake --install "${PS5_BUILD}" --prefix "${STAGE}"
      cp "${ELF}" "${STAGE}/bgdi.elf"
      cp "${TITLEDIR}/main.dcb" "${STAGE}/main.dcb"
      cp /src/platforms/web/demo/*.dcb "${STAGE}/"
      test -s "${STAGE}/bennugd64-ps5-title.zip"
      test -s "${STAGE}/bgdi.elf"
      test -s "${STAGE}/main.dcb"
    '
  exit 0
fi

if [[ "${PLATFORM}" == "xbox" ]]; then
  echo "image: ${IMAGE}"
  echo "preset: xbox-host + xbox-i386"
  echo "version: ${BENNUGD_VERSION}"
  scrub_fetchcontent "${ROOT}/build-xbox-host/_deps"
  scrub_fetchcontent "${ROOT}/build-xbox-i386/_deps"
  mkdir -p "${ROOT}/build-xbox-i386/_deps"
  prefetch_github_archive "${ROOT}/build-xbox-i386/_deps/sdl3-src" \
    "https://github.com/libsdl-org/SDL/archive/refs/tags/${SDL3_REF:-release-3.4.14}.tar.gz"
  prefetch_github_archive "${ROOT}/build-xbox-i386/_deps/sdl3_mixer-src" \
    "https://github.com/libsdl-org/SDL_mixer/archive/refs/tags/${SDL3_MIXER_REF:-release-3.2.4}.tar.gz"
  docker run --platform linux/amd64 --rm \
    -v "${ROOT}:/src" \
    -w /src \
    -e HOME=/tmp \
    -e NXDK_DIR=/usr/src/nxdk \
    -e BENNUGD_VERSION="${BENNUGD_VERSION}" \
    -e SDL3_REF="${SDL3_REF:-release-3.4.14}" \
    -e SDL3_MIXER_REF="${SDL3_MIXER_REF:-release-3.2.4}" \
    "${IMAGE}" \
    /bin/bash -lc '
      set -euo pipefail
      eval "$($NXDK_DIR/bin/activate -s)"
      HOST_BUILD=/src/build-xbox-host
      XBOX_BUILD=/src/build-xbox-i386
      STAGE=/src/dist/xbox-i386-static
      rm -rf "${STAGE}"
      mkdir -p "${STAGE}"

      cmake --preset xbox-host -DBENNUGD_VERSION="${BENNUGD_VERSION}"
      cmake --build --preset xbox-host
      /src/scripts/compile-web-demos.sh "${HOST_BUILD}/core/bgdc/src/bgdc"

      rm -f "${XBOX_BUILD}/CMakeCache.txt"
      cmake --preset xbox-i386 \
        -DBENNUGD_VERSION="${BENNUGD_VERSION}" \
        -DSDL_THREADS=ON \
        -DWINDOWS=ON \
        -DCMAKE_RC_COMPILER=/usr/bin/llvm-rc
      cmake --build --preset xbox-i386

      cmake --install "${XBOX_BUILD}" --prefix "${STAGE}"
      XBE="${XBOX_BUILD}/core/bgdi/src/default.xbe"
      if [[ ! -s "${XBE}" ]]; then
        XBE="$(find "${XBOX_BUILD}" -name default.xbe | head -n 1)"
      fi
      test -n "${XBE}"
      test -s "${XBE}"
      cp "${XBE}" "${STAGE}/default.xbe"
      cp /src/platforms/web/demo/hello.dcb "${STAGE}/main.dcb"
      cp /src/platforms/xbox/key2joy.cfg "${STAGE}/key2joy.cfg"
      test -s "${STAGE}/main.dcb"
      test -s "${STAGE}/key2joy.cfg"

      # xemu boots XISOs; extract-xiso ships with nxdk.
      XISO_DIR=/src/build-xbox-xiso
      EXTRACT_XISO="${NXDK_DIR}/tools/extract-xiso/build/extract-xiso"
      test -x "${EXTRACT_XISO}"
      rm -rf "${XISO_DIR}"
      mkdir -p "${XISO_DIR}"
      cp "${STAGE}/default.xbe" "${XISO_DIR}/default.xbe"
      cp "${STAGE}/main.dcb" "${XISO_DIR}/main.dcb"
      cp "${STAGE}/key2joy.cfg" "${XISO_DIR}/key2joy.cfg"
      "${EXTRACT_XISO}" -q -c "${XISO_DIR}" "${STAGE}/bennugd64.iso"
      test -s "${STAGE}/bennugd64.iso"

      bash /src/scripts/generate-install-md.sh \
        "bennugd64-${BENNUGD_VERSION}-xbox-i386-static" "${STAGE}"
      test -s "${STAGE}/default.xbe"
      test -s "${STAGE}/main.dcb"
      test -s "${STAGE}/bennugd64.iso"
      test -s "${STAGE}/INSTALL.md"
    '
  exit 0
fi

if [[ "${PLATFORM}" == "xbox360" ]]; then
  echo "image: ${IMAGE}"
  echo "preset: xbox360-host + xbox360-powerpc"
  echo "version: ${BENNUGD_VERSION}"
  scrub_fetchcontent "${ROOT}/build-xbox360-host/_deps"
  scrub_fetchcontent "${ROOT}/build-xbox360-powerpc/_deps"
  mkdir -p "${ROOT}/build-xbox360-powerpc/_deps"
  prefetch_github_archive "${ROOT}/build-xbox360-powerpc/_deps/sdl3-src" \
    "https://github.com/libsdl-org/SDL/archive/refs/tags/${SDL3_REF:-release-3.4.14}.tar.gz"
  prefetch_github_archive "${ROOT}/build-xbox360-powerpc/_deps/sdl3_mixer-src" \
    "https://github.com/libsdl-org/SDL_mixer/archive/refs/tags/${SDL3_MIXER_REF:-release-3.2.4}.tar.gz"
  docker run --platform linux/amd64 --rm \
    -u "$(id -u):$(id -g)" \
    -v "${ROOT}:/src" \
    -w /src \
    -e HOME=/tmp \
    -e BENNUGD_VERSION="${BENNUGD_VERSION}" \
    -e BUILD_TYPE="${BUILD_TYPE:-Release}" \
    -e ZLIB_VERSION="${ZLIB_VERSION:-1.3.1}" \
    -e LIBPNG_VERSION="${LIBPNG_VERSION:-1.6.47}" \
    -e SDL3_REF="${SDL3_REF:-release-3.4.14}" \
    -e SDL3_MIXER_REF="${SDL3_MIXER_REF:-release-3.2.4}" \
    "${IMAGE}" \
    bash -c 'set -euo pipefail
      unset CC CXX CFLAGS CXXFLAGS
      HOST_BUILD=/src/build-xbox360-host
      XBOX_BUILD=/src/build-xbox360-powerpc
      STAGE=/src/dist/xbox360-powerpc-static
      COMMON=(
        -DBENNUGD_VERSION="${BENNUGD_VERSION}"
        -DBENNUGD_ZLIB_VERSION="${ZLIB_VERSION}"
        -DBENNUGD_LIBPNG_VERSION="${LIBPNG_VERSION}"
        -DBENNUGD_SDL3_REF="${SDL3_REF}"
        -DBENNUGD_SDL3_MIXER_REF="${SDL3_MIXER_REF}"
      )
      cmake --preset xbox360-host "${COMMON[@]}"
      cmake --build --preset xbox360-host
      /src/scripts/compile-web-demos.sh "${HOST_BUILD}/core/bgdc/src/bgdc"
      cmake --preset xbox360-powerpc "${COMMON[@]}"
      cmake --build --preset xbox360-powerpc
      ELF="${XBOX_BUILD}/core/bgdi/src/bgdi.elf"
      ELF32="${XBOX_BUILD}/core/bgdi/src/bgdi.elf32"
      test -s "${ELF}"
      test -s "${ELF32}"
      rm -rf "${STAGE}"
      mkdir -p "${STAGE}"
      cmake --install "${XBOX_BUILD}" --prefix "${STAGE}"
      cp "${ELF}" "${STAGE}/bgdi.elf"
      cp "${ELF32}" "${STAGE}/xenon.elf"
      cp /src/platforms/web/demo/*.dcb "${STAGE}/"
      cp /src/platforms/web/demo/hello.dcb "${STAGE}/main.dcb"
      cp /src/platforms/xbox360/key2joy.cfg "${STAGE}/key2joy.cfg"
      bash /src/scripts/generate-install-md.sh \
        "bennugd64-${BENNUGD_VERSION}-xbox360-powerpc-static" "${STAGE}"
      test -s "${STAGE}/xenon.elf"
      test -s "${STAGE}/main.dcb"
      test -s "${STAGE}/INSTALL.md"
    '
  exit 0
fi

if [[ "${PLATFORM}" == "pandora" ]]; then
  echo "image: ${IMAGE}"
  echo "preset: pandora-host + pandora-arm"
  echo "version: ${BENNUGD_VERSION}"
  scrub_fetchcontent "${ROOT}/build-pandora-host/_deps"
  scrub_fetchcontent "${ROOT}/build-pandora-arm/_deps"
  mkdir -p "${ROOT}/build-pandora-arm/_deps"
  prefetch_github_archive "${ROOT}/build-pandora-arm/_deps/libpng-src" \
    "https://github.com/pnggroup/libpng/archive/refs/tags/v${LIBPNG_VERSION:-1.6.47}.tar.gz"
  prefetch_github_archive "${ROOT}/build-pandora-arm/_deps/sdl3-src" \
    "https://github.com/libsdl-org/SDL/archive/refs/tags/${SDL3_REF:-release-3.4.14}.tar.gz"
  prefetch_github_archive "${ROOT}/build-pandora-arm/_deps/sdl3_mixer-src" \
    "https://github.com/libsdl-org/SDL_mixer/archive/refs/tags/${SDL3_MIXER_REF:-release-3.2.4}.tar.gz"
  docker run --platform linux/amd64 --rm \
    -u "$(id -u):$(id -g)" \
    -v "${ROOT}:/src" \
    -w /src \
    -e HOME=/tmp \
    -e BENNUGD_VERSION="${BENNUGD_VERSION}" \
    -e BUILD_TYPE="${BUILD_TYPE:-Release}" \
    -e ZLIB_VERSION="${ZLIB_VERSION:-1.3.1}" \
    -e LIBPNG_VERSION="${LIBPNG_VERSION:-1.6.47}" \
    -e SDL3_REF="${SDL3_REF:-release-3.4.14}" \
    -e SDL3_MIXER_REF="${SDL3_MIXER_REF:-release-3.2.4}" \
    "${IMAGE}" \
    bash -c 'set -euo pipefail
      unset CC CXX CFLAGS CXXFLAGS
      test -x /opt/openpandora/bin/arm-angstrom-linux-gnueabi-gcc
      HOST_BUILD=/src/build-pandora-host
      PND_BUILD=/src/build-pandora-arm
      PNDDIR=/src/build-pandora-pnd
      STAGE=/src/dist/pandora-arm-static
      FETCH_DIR="${HOST_BUILD}/_deps"
      COMMON=(
        -DBENNUGD_VERSION="${BENNUGD_VERSION}"
        -DBENNUGD_ZLIB_VERSION="${ZLIB_VERSION}"
        -DBENNUGD_LIBPNG_VERSION="${LIBPNG_VERSION}"
        -DBENNUGD_SDL3_REF="${SDL3_REF}"
        -DBENNUGD_SDL3_MIXER_REF="${SDL3_MIXER_REF}"
      )
      cmake --preset pandora-host "${COMMON[@]}"
      cmake --build --preset pandora-host
      /src/scripts/compile-web-demos.sh "${HOST_BUILD}/core/bgdc/src/bgdc"
      cmake --preset pandora-arm \
        "${COMMON[@]}" \
        -DFETCHCONTENT_SOURCE_DIR_ZLIB="${FETCH_DIR}/zlib-src" \
        -DFETCHCONTENT_SOURCE_DIR_LIBPNG="${PND_BUILD}/_deps/libpng-src" \
        -DFETCHCONTENT_SOURCE_DIR_SDL3="${PND_BUILD}/_deps/sdl3-src" \
        -DFETCHCONTENT_SOURCE_DIR_SDL3_MIXER="${PND_BUILD}/_deps/sdl3_mixer-src"
      cmake --build --preset pandora-arm
      BGDI="${PND_BUILD}/core/bgdi/src/bgdi"
      test -s "${BGDI}"
      rm -rf "${PNDDIR}"
      mkdir -p "${PNDDIR}" "${STAGE}"
      cp "${BGDI}" "${PNDDIR}/bgdi"
      chmod +x "${PNDDIR}/bgdi"
      cp /src/platforms/web/demo/*.dcb "${PNDDIR}/"
      cp /src/platforms/web/demo/hello.dcb "${PNDDIR}/main.dcb"
      cp /src/platforms/pandora/PXML.xml "${PNDDIR}/PXML.xml"
      PND="${STAGE}/bennugd64.pnd"
      mksquashfs "${PNDDIR}" "${PND}" -all-root -noappend -no-xattrs
      cmake --install "${PND_BUILD}" --prefix "${STAGE}"
      cp "${BGDI}" "${STAGE}/bgdi"
      cp "${PNDDIR}/"* "${STAGE}/" 2>/dev/null || true
      test -s "${STAGE}/bennugd64.pnd"
      test -s "${STAGE}/bgdi"
    '
  exit 0
fi

if [[ "${PLATFORM}" == "zeebo" ]]; then
  echo "image: ${IMAGE}"
  echo "preset: zeebo-host + zeebo-arm"
  echo "version: ${BENNUGD_VERSION}"
  scrub_fetchcontent "${ROOT}/build-zeebo-host/_deps"
  scrub_fetchcontent "${ROOT}/build-zeebo-arm/_deps"
  rm -f "${ROOT}/build-zeebo-arm/CMakeCache.txt"
  rm -rf "${ROOT}/build-zeebo-arm/CMakeFiles"
  mkdir -p "${ROOT}/build-zeebo-arm/_deps"
  prefetch_github_archive "${ROOT}/build-zeebo-arm/_deps/libpng-src" \
    "https://github.com/pnggroup/libpng/archive/refs/tags/v${LIBPNG_VERSION:-1.6.47}.tar.gz"
  prefetch_github_archive "${ROOT}/build-zeebo-arm/_deps/sdl3-src" \
    "https://github.com/libsdl-org/SDL/archive/refs/tags/${SDL3_REF:-release-3.4.14}.tar.gz"
  prefetch_github_archive "${ROOT}/build-zeebo-arm/_deps/sdl3_mixer-src" \
    "https://github.com/libsdl-org/SDL_mixer/archive/refs/tags/${SDL3_MIXER_REF:-release-3.2.4}.tar.gz"
  ELF2MOD_X="${ROOT}/build-zeebo-arm/elf2mod.x"
  if [[ -n "${ZEEBO_TOOLSET:-}" && -f "${ZEEBO_TOOLSET}/bin/elf2mod/src/gnu/elf2mod.x" ]]; then
    ELF2MOD_X="${ZEEBO_TOOLSET}/bin/elf2mod/src/gnu/elf2mod.x"
    echo "elf2mod script: ${ZEEBO_TOOLSET}"
  else
    docker run --platform linux/amd64 --rm "${IMAGE}" \
      cat /opt/brew-toolset/bin/elf2mod/src/gnu/elf2mod.x \
      > "${ELF2MOD_X}"
  fi
  python3 "${ROOT}/scripts/zeebo-elf2mod-script.py" \
    "${ELF2MOD_X}" \
    "${ROOT}/build-zeebo-arm/elf2mod-zeebo.x"
  docker run --platform linux/amd64 --rm \
    -u "$(id -u):$(id -g)" \
    -v "${ROOT}:/src" \
    -w /src \
    -e HOME=/tmp \
    -e BENNUGD_VERSION="${BENNUGD_VERSION}" \
    -e BUILD_TYPE="${BUILD_TYPE:-Release}" \
    -e ZLIB_VERSION="${ZLIB_VERSION:-1.3.1}" \
    -e LIBPNG_VERSION="${LIBPNG_VERSION:-1.6.47}" \
    -e SDL3_REF="${SDL3_REF:-release-3.4.14}" \
    -e SDL3_MIXER_REF="${SDL3_MIXER_REF:-release-3.2.4}" \
    -e ZEEBO_TOOLCHAIN=/opt/zeebo \
    -e ZEEBO_ELF2MOD_X=/src/build-zeebo-arm/elf2mod-zeebo.x \
    "${IMAGE}" \
    bash -c 'set -euo pipefail
      unset CC CXX CFLAGS CXXFLAGS
      test -x /opt/zeebo/bin/arm-none-eabi-gcc
      HOST_BUILD=/src/build-zeebo-host
      ZEEBO_BUILD=/src/build-zeebo-arm
      STAGE=/src/dist/zeebo-arm-static
      FETCH_DIR="${HOST_BUILD}/_deps"
      COMMON=(
        -DBENNUGD_VERSION="${BENNUGD_VERSION}"
        -DBENNUGD_ZLIB_VERSION="${ZLIB_VERSION}"
        -DBENNUGD_LIBPNG_VERSION="${LIBPNG_VERSION}"
        -DBENNUGD_SDL3_REF="${SDL3_REF}"
        -DBENNUGD_SDL3_MIXER_REF="${SDL3_MIXER_REF}"
      )
      cmake --preset zeebo-host "${COMMON[@]}"
      cmake --build --preset zeebo-host
      /src/scripts/compile-web-demos.sh "${HOST_BUILD}/core/bgdc/src/bgdc"
      ZEEBO_MOD=()
      if [[ -n "${ZEEBO_ELF2MOD_X:-}" ]]; then
        ZEEBO_MOD=(-DZEEBO_ELF2MOD_X="${ZEEBO_ELF2MOD_X}")
      fi
      cmake --preset zeebo-arm \
        "${COMMON[@]}" \
        "${ZEEBO_MOD[@]}" \
        -DFETCHCONTENT_SOURCE_DIR_ZLIB="${FETCH_DIR}/zlib-src" \
        -DFETCHCONTENT_SOURCE_DIR_LIBPNG="${ZEEBO_BUILD}/_deps/libpng-src" \
        -DFETCHCONTENT_SOURCE_DIR_SDL3="${ZEEBO_BUILD}/_deps/sdl3-src" \
        -DFETCHCONTENT_SOURCE_DIR_SDL3_MIXER="${ZEEBO_BUILD}/_deps/sdl3_mixer-src"
      cmake --build --preset zeebo-arm
      ELF="${ZEEBO_BUILD}/core/bgdi/src/bgdi.elf"
      test -s "${ELF}"
      arm-none-eabi-readelf -h "${ELF}" | grep -q "little endian"
      rm -rf "${STAGE}"
      mkdir -p "${STAGE}"
      cmake --install "${ZEEBO_BUILD}" --prefix "${STAGE}"
      cp "${ELF}" "${STAGE}/bgdi.elf"
      cp /src/platforms/web/demo/*.dcb "${STAGE}/"
      cp /src/platforms/web/demo/hello.dcb "${STAGE}/main.dcb"
      bash /src/scripts/generate-install-md.sh \
        "bennugd64-${BENNUGD_VERSION}-zeebo-arm-static" "${STAGE}"
      test -s "${STAGE}/bgdi.elf"
      test -s "${STAGE}/main.dcb"
      test -s "${STAGE}/INSTALL.md"
    '
  python3 "${ROOT}/scripts/zeebo-elf2mod-prep.py" \
    "${ROOT}/dist/zeebo-arm-static/bgdi.elf" \
    "${ROOT}/build-zeebo-arm/bgdi.modin.elf"
  ZEEBO_STAGE="${ROOT}/dist/zeebo-arm-static"
  mkdir -p "${ZEEBO_STAGE}/mif" "${ZEEBO_STAGE}/mod/bgdi/udata"
  cp "${ROOT}/platforms/zeebo/bgdi.mif" "${ZEEBO_STAGE}/mif/bgdi.mif"
  cp "${ZEEBO_STAGE}/main.dcb" "${ZEEBO_STAGE}/mod/bgdi/main.dcb"
  cp "${ROOT}/platforms/zeebo/key2joy.cfg" "${ZEEBO_STAGE}/mod/bgdi/key2joy.cfg"
  ZEEBO_WINE_MOUNT=()
  if [[ -n "${ZEEBO_TOOLSET:-}" && -f "${ZEEBO_TOOLSET}/bin/elf2mod.exe" ]]; then
    ZEEBO_WINE_MOUNT=(-v "${ZEEBO_TOOLSET}:/opt/brew-toolset:ro")
  fi
  docker run --platform linux/amd64 --rm \
    -v "${ZEEBO_STAGE}:/stage" \
    -v "${ROOT}/build-zeebo-arm:/work" \
    "${ZEEBO_WINE_MOUNT[@]}" \
    -e WINEDEBUG=-all \
    "${IMAGE}" \
    bash -lc "test -x /opt/brew-toolset/bin/elf2mod.exe && wine /opt/brew-toolset/bin/elf2mod.exe -output /stage/mod/bgdi/bgdi.mod /work/bgdi.modin.elf && chown $(id -u):$(id -g) /stage/mod/bgdi/bgdi.mod"
  test -s "${ZEEBO_STAGE}/mif/bgdi.mif"
  test -s "${ZEEBO_STAGE}/mod/bgdi/bgdi.mod"
  test -s "${ZEEBO_STAGE}/mod/bgdi/main.dcb"
  bash "${ROOT}/scripts/generate-install-md.sh" \
    "bennugd64-${BENNUGD_VERSION}-zeebo-arm-static" "${ROOT}/dist/zeebo-arm-static"
  exit 0
fi

if [[ "${PLATFORM}" == "wii" ]]; then
  echo "image: ${IMAGE}"
  echo "preset: wii-host + wii-powerpc"
  echo "version: ${BENNUGD_VERSION}"
  scrub_fetchcontent "${ROOT}/build-wii-host/_deps"
  scrub_fetchcontent "${ROOT}/build-wii-powerpc/_deps"
  docker run --platform linux/amd64 --rm \
    -u "$(id -u):$(id -g)" \
    -v "${ROOT}:/src" \
    -w /src \
    -e HOME=/tmp \
    -e BENNUGD_VERSION="${BENNUGD_VERSION}" \
    -e BUILD_TYPE="${BUILD_TYPE:-Release}" \
    -e ZLIB_VERSION="${ZLIB_VERSION:-1.3.1}" \
    -e LIBPNG_VERSION="${LIBPNG_VERSION:-1.6.47}" \
    -e SDL3_REF="${SDL3_REF:-release-3.4.14}" \
    -e SDL3_WII_REF="${SDL3_WII_REF:-fixes}" \
    -e SDL3_MIXER_REF="${SDL3_MIXER_REF:-release-3.2.4}" \
    "${IMAGE}" \
    bash -c 'set -euo pipefail
      unset CC CXX CFLAGS CXXFLAGS
      test -n "${DEVKITPRO:-}"
      test -x "${DEVKITPRO}/devkitPPC/bin/powerpc-eabi-gcc"
      HOST_BUILD=/src/build-wii-host
      WII_BUILD=/src/build-wii-powerpc
      APPDIR=/src/build-wii-app
      STAGE=/src/dist/wii-powerpc-static
      FETCH_DIR="${HOST_BUILD}/_deps"
      COMMON=(
        -DBENNUGD_VERSION="${BENNUGD_VERSION}"
        -DBENNUGD_ZLIB_VERSION="${ZLIB_VERSION}"
        -DBENNUGD_LIBPNG_VERSION="${LIBPNG_VERSION}"
        -DBENNUGD_SDL3_REF="${SDL3_REF}"
        -DBENNUGD_SDL3_WII_REF="${SDL3_WII_REF}"
        -DBENNUGD_SDL3_MIXER_REF="${SDL3_MIXER_REF}"
      )
      cmake --preset wii-host "${COMMON[@]}"
      cmake --build --preset wii-host
      /src/scripts/compile-web-demos.sh "${HOST_BUILD}/core/bgdc/src/bgdc"
      cmake --preset wii-powerpc \
        "${COMMON[@]}" \
        -DFETCHCONTENT_SOURCE_DIR_ZLIB="${FETCH_DIR}/zlib-src"
      cmake --build --preset wii-powerpc
      ELF=""
      for cand in \
        "${WII_BUILD}/core/bgdi/src/bgdi.elf" \
        "${WII_BUILD}/core/bgdi/src/bgdi"
      do
        if [[ -f "${cand}" ]]; then
          ELF="${cand}"
          break
        fi
      done
      if [[ -z "${ELF}" ]]; then
        ELF="$(find "${WII_BUILD}/core/bgdi" \( -type f -o -type l \) \( -name bgdi.elf -o -name bgdi \) | grep -v /CMakeFiles/ | head -n 1 || true)"
      fi
      test -n "${ELF}"
      test -s "${ELF}"
      ELF2DOL="$(command -v elf2dol || true)"
      if [[ -z "${ELF2DOL}" ]]; then
        for cand in "${DEVKITPRO}/tools/bin/elf2dol"; do
          if [[ -x "${cand}" ]]; then
            ELF2DOL="${cand}"
            break
          fi
        done
      fi
      test -n "${ELF2DOL}"
      rm -rf "${APPDIR}"
      mkdir -p "${APPDIR}" "${STAGE}/apps/bennugd64"
      cp /src/platforms/web/demo/*.dcb "${APPDIR}/"
      cp /src/platforms/web/demo/hello.dcb "${APPDIR}/main.dcb"
      cp /src/platforms/wii/key2joy.cfg "${APPDIR}/key2joy.cfg"
      sed "s|<version>dev</version>|<version>${BENNUGD_VERSION}</version>|" \
        /src/platforms/wii/meta.xml > "${APPDIR}/meta.xml"
      DOL="${APPDIR}/boot.dol"
      "${ELF2DOL}" "${ELF}" "${DOL}"
      python3 /src/scripts/wii/pad-wii-dol.py "${DOL}"
      cmake --install "${WII_BUILD}" --prefix "${STAGE}"
      # Debug sections sit at vaddr 0; strip so File→Open of the ELF cannot
      # map them over page 0 in Dolphin.
      if command -v powerpc-eabi-strip >/dev/null; then
        powerpc-eabi-strip -g "${ELF}" || true
      fi
      cp "${ELF}" "${STAGE}/bgdi.elf"
      cp "${APPDIR}/"* "${STAGE}/apps/bennugd64/"
      test -s "${STAGE}/apps/bennugd64/boot.dol"
      test -s "${STAGE}/apps/bennugd64/main.dcb"
      test -s "${STAGE}/bgdi.elf"
    '
  exit 0
fi

if [[ "${PLATFORM}" == "macos" ]]; then
  MACOS_ARCH="${MACOS_ARCH:-x86_64}"
  LINKAGE="static"
  for arg in "${SECOND}" "${3:-}"; do
    [[ -z "${arg}" ]] && continue
    case "${arg}" in
      static|shared|libretro) LINKAGE="${arg}" ;;
      arm64|aarch64) MACOS_ARCH="arm64" ;;
      x86_64|amd64) MACOS_ARCH="x86_64" ;;
      *)
        echo "${USAGE}" >&2
        exit 1
        ;;
    esac
  done
  PRESET="macos-${MACOS_ARCH}-${LINKAGE}"
  BUILD_DIR="/src/build-macos-${MACOS_ARCH}-${LINKAGE}"
  STAGE="/src/dist/macos-${MACOS_ARCH}-${LINKAGE}"
  echo "image: ${IMAGE}"
  echo "preset: ${PRESET}"
  echo "version: ${BENNUGD_VERSION}"
  # Failed configure leaves Darwin binutils unset in the cache.
  rm -f "${ROOT}/${BUILD_DIR#/src/}/CMakeCache.txt"
  rm -rf "${ROOT}/${BUILD_DIR#/src/}/CMakeFiles"
  scrub_fetchcontent "${ROOT}/${BUILD_DIR#/src/}/_deps"
  docker run --rm \
    -u "$(id -u):$(id -g)" \
    -v "${ROOT}:/src" \
    -w /src \
    -e HOME=/tmp \
    -e BENNUGD_VERSION="${BENNUGD_VERSION}" \
    -e ZLIB_VERSION="${ZLIB_VERSION:-1.3.1}" \
    -e LIBPNG_VERSION="${LIBPNG_VERSION:-1.6.47}" \
    -e SDL3_REF="${SDL3_REF:-release-3.4.14}" \
    -e SDL3_MIXER_REF="${SDL3_MIXER_REF:-release-3.2.4}" \
    -e PRESET="${PRESET}" \
    -e BUILD_DIR="${BUILD_DIR}" \
    -e STAGE="${STAGE}" \
    "${IMAGE}" \
    bash -c 'set -euo pipefail
      if command -v osxcross-conf >/dev/null; then
        eval "$(osxcross-conf)"
      fi
      cmake --preset "${PRESET}" \
        -DBENNUGD_VERSION="${BENNUGD_VERSION}" \
        -DBENNUGD_ZLIB_VERSION="${ZLIB_VERSION}" \
        -DBENNUGD_LIBPNG_VERSION="${LIBPNG_VERSION}" \
        -DBENNUGD_SDL3_REF="${SDL3_REF}" \
        -DBENNUGD_SDL3_MIXER_REF="${SDL3_MIXER_REF}"
      cmake --build --preset "${PRESET}"
      cmake --install "${BUILD_DIR}" --prefix "${STAGE}"
      bash /src/scripts/macos/codesign.sh "${STAGE}"
    '
  exit 0
fi

LINKAGE="${SECOND}"
case "${LINKAGE}" in
  static|shared|libretro) ;;
  *)
    echo "${USAGE}" >&2
    exit 1
    ;;
esac

if [[ "${PLATFORM}" == "windows" ]]; then
  PRESET="windows-${LINKAGE}"
  BUILD_DIR="/src/build-windows-${LINKAGE}"
  STAGE="/src/dist/windows-x86_64-${LINKAGE}"
else
  PRESET="${LINKAGE}"
  BUILD_DIR="/src/build-${LINKAGE}"
  STAGE="/src/dist/linux-${LINKAGE}"
fi

echo "image: ${IMAGE}"
echo "preset: ${PRESET}"
echo "version: ${BENNUGD_VERSION}"

scrub_fetchcontent "${ROOT}/${BUILD_DIR#/src/}/_deps"

docker run --rm \
  -u "$(id -u):$(id -g)" \
  -v "${ROOT}:/src" \
  -w /src \
  -e HOME=/tmp \
  -e BENNUGD_VERSION="${BENNUGD_VERSION}" \
  -e ZLIB_VERSION="${ZLIB_VERSION:-1.3.1}" \
  -e LIBPNG_VERSION="${LIBPNG_VERSION:-1.6.47}" \
  -e SDL3_REF="${SDL3_REF:-release-3.4.14}" \
  -e SDL3_MIXER_REF="${SDL3_MIXER_REF:-release-3.2.4}" \
  -e PRESET="${PRESET}" \
  -e BUILD_DIR="${BUILD_DIR}" \
  -e STAGE="${STAGE}" \
  "${IMAGE}" \
  bash -c 'set -euo pipefail
    cmake --preset "${PRESET}" \
      -DBENNUGD_VERSION="${BENNUGD_VERSION}" \
      -DBENNUGD_ZLIB_VERSION="${ZLIB_VERSION}" \
      -DBENNUGD_LIBPNG_VERSION="${LIBPNG_VERSION}" \
      -DBENNUGD_SDL3_REF="${SDL3_REF}" \
      -DBENNUGD_SDL3_MIXER_REF="${SDL3_MIXER_REF}"
    cmake --build --preset "${PRESET}"
    cmake --install "${BUILD_DIR}" --prefix "${STAGE}"
    if [[ "${PRESET}" != windows-* && "${PRESET}" != *libretro* ]]; then
      ctest --preset "${PRESET}" --output-on-failure
    fi
  '
