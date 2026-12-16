# shellcheck shell=bash
# Sourced by scripts/build.sh.

DOCKER_BUILD_ARGS+=(
  "EMSCRIPTEN_VERSION=${EMSCRIPTEN_VERSION}"
)
