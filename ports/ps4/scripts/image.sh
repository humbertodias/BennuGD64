# shellcheck shell=bash
# Sourced by scripts/build.sh.

DOCKER_PLATFORM=linux/amd64
DOCKER_BUILD+=(
  --build-arg "OO_PS4_TOOLCHAIN_VERSION=${OO_PS4_TOOLCHAIN_VERSION}"
  --build-arg "OO_PS4_TOOLCHAIN_ASSET=${OO_PS4_TOOLCHAIN_ASSET}"
)
