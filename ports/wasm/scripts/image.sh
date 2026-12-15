# shellcheck shell=bash
# Sourced by scripts/build.sh.

DOCKER_BUILD+=(
  --build-arg "EMSCRIPTEN_VERSION=${EMSCRIPTEN_VERSION}"
)
