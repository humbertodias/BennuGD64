# shellcheck shell=bash
# Sourced by scripts/build.sh.

DOCKER_BUILD+=(
  --build-arg "PS5_PAYLOAD_SDK_VERSION=${PS5_PAYLOAD_SDK_VERSION}"
)
