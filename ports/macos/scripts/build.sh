# shellcheck shell=bash
# Sourced by scripts/build.sh.

PACKAGE_RUNNER=(bash /src/ports/shared/scripts/sdk-cmake.sh macos)
PACKAGE_CMAKE_ARGS=(-DCODESIGN=ON)
