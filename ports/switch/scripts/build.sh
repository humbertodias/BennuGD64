# shellcheck shell=bash
# Sourced by scripts/build.sh.

PACKAGE_DOCKER_ARGS=(-e SDL3_SWITCH_REF)
source "${ROOT}/ports/shared/scripts/cmake-package.sh"
