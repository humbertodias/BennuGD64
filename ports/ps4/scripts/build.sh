# shellcheck shell=bash
# Sourced by scripts/build.sh.

PACKAGE_DOCKER_ARGS=(-e DOTNET_SYSTEM_GLOBALIZATION_INVARIANT=1)
source "${ROOT}/ports/shared/scripts/cmake-package.sh"
