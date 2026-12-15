# shellcheck shell=bash

if [[ "${LIBRETRO_SIM}" == "1" ]]; then
  PRESET=ios-simulator-arm64-libretro
  LIBRETRO_SDK_ENV=IPHONESIMULATOR_SDK
  LIBRETRO_SDK_NAME=iPhoneSimulator
else
  PRESET=ios-arm64-libretro
  LIBRETRO_SDK_ENV=IPHONEOS_SDK
  LIBRETRO_SDK_NAME=iPhoneOS
fi
