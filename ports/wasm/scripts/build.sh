# shellcheck shell=bash
# Sourced by scripts/build.sh.

PACKAGE_DOCKER_ARGS=(-e WASI_SDK_VERSION -e WASI_SDK_VERSION_FULL -e EM_CACHE=/tmp/emscripten-cache)
PACKAGE_RUNNER=(bash -c '
  source "${EMSDK}/emsdk_env.sh" || exit
  unset CC CXX CFLAGS CXXFLAGS
  exec cmake "$@"
' bash)
PACKAGE_CMAKE_ARGS=(-DCONFIGURE_WRAPPER=emcmake "-DCONFIGURE_OPTIONS=-DCMAKE_BUILD_TYPE=${BUILD_TYPE:-Release}")
source "${ROOT}/ports/shared/scripts/cmake-package.sh"
