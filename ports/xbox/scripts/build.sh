# shellcheck shell=bash
# Sourced by scripts/build.sh.

PACKAGE_CMAKE_ARGS=()
FETCH_DIR="${ROOT}/build-${PLATFORM}-package/_deps"
mkdir -p "${FETCH_DIR}"
prefetch_github_archive "${FETCH_DIR}/sdl3-src" \
  "https://github.com/libsdl-org/SDL/archive/refs/tags/${SDL3_REF}.tar.gz"
prefetch_github_archive "${FETCH_DIR}/sdl3_mixer-src" \
  "https://github.com/libsdl-org/SDL_mixer/archive/refs/tags/${SDL3_MIXER_REF}.tar.gz"
SOURCE_OPTIONS="-DFETCHCONTENT_SOURCE_DIR_SDL3=/src/build-${PLATFORM}-package/_deps/sdl3-src"
SOURCE_OPTIONS+=";-DFETCHCONTENT_SOURCE_DIR_SDL3_MIXER=/src/build-${PLATFORM}-package/_deps/sdl3_mixer-src"
PACKAGE_DOCKER_ARGS=(-e NXDK_DIR=/usr/src/nxdk)
PACKAGE_RUNNER=(bash -lc 'set -e; eval "$("$NXDK_DIR/bin/activate" -s)"; exec cmake "$@"' bash)
PACKAGE_CMAKE_ARGS+=("-DCONFIGURE_OPTIONS=${SOURCE_OPTIONS}")
source "${ROOT}/ports/shared/scripts/cmake-package.sh"
