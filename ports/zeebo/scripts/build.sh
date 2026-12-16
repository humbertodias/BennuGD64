# shellcheck shell=bash
# Sourced by scripts/build.sh.

PACKAGE_RUNNER=(cmake)
PACKAGE_CMAKE_ARGS=()
prefetch_package_sources SDL3 SDL3_MIXER LIBPNG
PACKAGE_DOCKER_ARGS=(-e ZEEBO_TOOLCHAIN=/opt/zeebo)
if [[ -n "${ZEEBO_TOOLSET:-}" && -f "${ZEEBO_TOOLSET}/bin/elf2mod.exe" ]]; then
  PACKAGE_DOCKER_ARGS+=(-v "${ZEEBO_TOOLSET}:/opt/brew-toolset:ro")
fi
