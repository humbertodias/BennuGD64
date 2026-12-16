# shellcheck shell=bash
# Resolve the preset and paths relative to the checkout for either build mode.

PACKAGE_LINKAGE=static
PACKAGE_ARCH=""
APPLE_VARIANT=device
SDK_ENV=""
SDK_PATH=""

if [[ "${IS_LIBRETRO}" == "1" ]]; then
  PACKAGE_LINKAGE=libretro
  for arg in "$@"; do
    case "${arg}" in
      ""|libretro|libretro-config|device|static|shared) ;;
      arm64|aarch64) PACKAGE_ARCH=arm64 ;;
      x86_64|amd64) PACKAGE_ARCH=x86_64 ;;
      simulator) APPLE_VARIANT=simulator ;;
      *) echo "${USAGE}" >&2; exit 1 ;;
    esac
  done
elif [[ "${PLATFORM}" == macos ]]; then
  PACKAGE_ARCH="${MACOS_ARCH:-x86_64}"
  for arg in "${1:-}" "${2:-}"; do
    case "${arg}" in
      static|shared) PACKAGE_LINKAGE="${arg}" ;;
      arm64|aarch64) PACKAGE_ARCH=arm64 ;;
      x86_64|amd64) PACKAGE_ARCH=x86_64 ;;
      "") ;;
      *) echo "${USAGE}" >&2; exit 1 ;;
    esac
  done
elif [[ "${PLATFORM}" == linux || "${PLATFORM}" == windows ]]; then
  case "${SECOND}" in
    static|shared) PACKAGE_LINKAGE="${SECOND}" ;;
    *) echo "${USAGE}" >&2; exit 1 ;;
  esac
elif [[ "${PLATFORM}" == ios || "${PLATFORM}" == tvos ]]; then
  case "${SECOND}" in
    static|shared|device) ;;
    simulator) APPLE_VARIANT=simulator ;;
    *) echo "${USAGE}" >&2; exit 1 ;;
  esac
fi

case "${PLATFORM}" in
  linux) PACKAGE_TARGET=linux ;;
  wasm) PACKAGE_TARGET=web-wasm32 ;;
  macos) PACKAGE_TARGET="macos-${PACKAGE_ARCH:-x86_64}" ;;
  ios|tvos)
    configure_apple_sdk "${APPLE_VARIANT}"
    PACKAGE_TARGET="${PLATFORM}-arm64"
    if [[ "${APPLE_VARIANT}" == simulator ]]; then
      PACKAGE_TARGET="${PLATFORM}-simulator-arm64"
      if [[ "${IS_LIBRETRO}" == "0" && "$(uname -s)" == Darwin ]]; then
        NATIVE_APPLE_SIM=1
      fi
    fi
    ;;
  android) PACKAGE_TARGET=android-arm64 ;;
  dreamcast) PACKAGE_TARGET=dreamcast-sh4 ;;
  pandora|vita|zeebo) PACKAGE_TARGET="${PLATFORM}-arm" ;;
  ps2|psp) PACKAGE_TARGET="${PLATFORM}-mips" ;;
  ps3) PACKAGE_TARGET=ps3-ppu ;;
  ps4|ps5|windows) PACKAGE_TARGET="${PLATFORM}-x86_64" ;;
  switch) PACKAGE_TARGET=switch-aarch64 ;;
  wii|xbox360) PACKAGE_TARGET="${PLATFORM}-powerpc" ;;
  xbox) PACKAGE_TARGET=xbox-i386 ;;
  *)
    if [[ "${IS_LIBRETRO}" == "1" ]]; then
      echo "Libretro is unavailable for ${PLATFORM}." >&2
      exit 1
    fi
    PACKAGE_TARGET="${PLATFORM}"
    ;;
esac

case "${PLATFORM}:${PACKAGE_LINKAGE}" in
  linux:*) PACKAGE_PRESET="${PACKAGE_LINKAGE}" ;;
  windows:*|wasm:libretro) PACKAGE_PRESET="${PLATFORM}-${PACKAGE_LINKAGE}" ;;
  macos:*|*:libretro) PACKAGE_PRESET="${PACKAGE_TARGET}-${PACKAGE_LINKAGE}" ;;
  ios:*|tvos:*)
    PACKAGE_PRESET="${PLATFORM}-package"
    if [[ "${APPLE_VARIANT}" == simulator ]]; then
      PACKAGE_PRESET="${PLATFORM}-simulator-cross-package"
      if [[ "${NATIVE_APPLE_SIM}" == 1 ]]; then
        PACKAGE_PRESET="${PLATFORM}-simulator-package"
      fi
    fi
    ;;
  *) PACKAGE_PRESET="${PLATFORM}-package" ;;
esac

package_paths="$(cmake "-DPRESET=${PACKAGE_PRESET}" -P "${ROOT}/ports/shared/cmake/PresetPaths.cmake")"
{
  IFS= read -r PACKAGE_BUILD_DIR
  IFS= read -r PACKAGE_INSTALL_DIR
} <<< "${package_paths}"
