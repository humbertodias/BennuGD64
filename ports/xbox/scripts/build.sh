# shellcheck shell=bash
# Sourced by scripts/build.sh.

PACKAGE_CMAKE_ARGS=()
prefetch_package_sources SDL3 SDL3_MIXER
PACKAGE_DOCKER_ARGS=(-e NXDK_DIR=/usr/src/nxdk)
PACKAGE_RUNNER=(bash -lc 'set -e; eval "$("$NXDK_DIR/bin/activate" -s)"; exec cmake "$@"' bash)
