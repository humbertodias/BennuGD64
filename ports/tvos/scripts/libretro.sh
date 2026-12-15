# shellcheck shell=bash

if [[ "${LIBRETRO_SIM}" == "1" ]]; then
  PRESET=tvos-simulator-arm64-libretro
  LIBRETRO_SDK_ENV=APPLETVSIMULATOR_SDK
  LIBRETRO_SDK_NAME=AppleTVSimulator
else
  PRESET=tvos-arm64-libretro
  LIBRETRO_SDK_ENV=APPLETVOS_SDK
  LIBRETRO_SDK_NAME=AppleTVOS
fi
