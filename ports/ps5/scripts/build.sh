# shellcheck shell=bash
# Sourced by scripts/build.sh.

PACKAGE_RUNNER=(cmake)
PACKAGE_CMAKE_ARGS=()
PACKAGE_DOCKER_ARGS=(-e PS5_PAYLOAD_SDK=/opt/ps5-payload-sdk)
source "${ROOT}/ports/shared/scripts/cmake-package.sh"
