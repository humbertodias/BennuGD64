# shellcheck shell=bash

LIBRETRO_ARCH=""
LIBRETRO_SIM=0
for arg in "$@"; do
  [[ -z "${arg}" || "${arg}" == "libretro" || "${arg}" == "libretro-config" ]] && continue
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
PRESET=""
TARGET_ARCH=""
LIBRETRO_DIST=""
SDK_ENV=""
SDK_PATH=""

case "${PLATFORM}" in
  linux) PRESET=libretro; LIBRETRO_DIST=linux-libretro ;;
  windows) PRESET=windows-libretro; LIBRETRO_DIST=windows-x86_64-libretro ;;
  wasm) PRESET=wasm-libretro; LIBRETRO_DIST=web-wasm32-libretro ;;
  android) TARGET_ARCH=arm64 ;;
  macos) TARGET_ARCH="${LIBRETRO_ARCH:-x86_64}" ;;
  ios|tvos)
    if [[ "${LIBRETRO_SIM}" == "1" ]]; then
      TARGET_ARCH=simulator-arm64
      configure_apple_sdk simulator
    else
      TARGET_ARCH=arm64
      configure_apple_sdk device
    fi
    ;;
  dreamcast) TARGET_ARCH=sh4 ;;
  pandora|vita|zeebo) TARGET_ARCH=arm ;;
  ps2|psp) TARGET_ARCH=mips ;;
  ps3) TARGET_ARCH=ppu ;;
  ps4|ps5) TARGET_ARCH=x86_64 ;;
  switch) TARGET_ARCH=aarch64 ;;
  wii|xbox360) TARGET_ARCH=powerpc ;;
  xbox) TARGET_ARCH=i386 ;;
  *)
    echo "Libretro is unavailable for ${PLATFORM}." >&2
    exit 1
    ;;
esac

PRESET="${PRESET:-${PLATFORM}-${TARGET_ARCH}-libretro}"
BUILD_DIR="/src/build-${PRESET}"
STAGE="/src/dist/${LIBRETRO_DIST:-${PRESET}}"
