# shellcheck shell=bash
# Sourced by scripts/build.sh.

DOCKER_BUILD+=(
  --build-arg "MACOSX_SDK=${MACOSX_SDK}"
  --build-arg "MACOSX_SDK_SHA256=${MACOSX_SDK_SHA256}"
  --build-arg "OSX_VERSION_MIN=${OSXCROSS_OSX_VERSION_MIN}"
  --build-arg "CMAKE_VERSION=${CMAKE_VERSION}"
)
