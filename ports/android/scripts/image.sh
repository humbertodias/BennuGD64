# shellcheck shell=bash
# Sourced by scripts/build.sh.

DOCKER_PLATFORM=linux/amd64
DOCKER_BUILD+=(
  --build-arg "ANDROID_NDK_VERSION=${ANDROID_NDK_VERSION}"
  --build-arg "ANDROID_CMDLINE_TOOLS=${ANDROID_CMDLINE_TOOLS}"
  --build-arg "ANDROID_COMPILE_SDK=${ANDROID_COMPILE_SDK}"
  --build-arg "ANDROID_BUILD_TOOLS=${ANDROID_BUILD_TOOLS}"
  --build-arg "GRADLE_VERSION=${GRADLE_VERSION}"
)
