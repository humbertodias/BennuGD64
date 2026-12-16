# shellcheck shell=bash
# Sourced by scripts/build.sh.

"${DOCKER_RUN[@]}" --rm \
  -u "$(id -u):$(id -g)" \
  -v "${ROOT}:/src" \
  -w /src \
  -e HOME=/tmp \
  "${IMAGE}" \
  bash -c 'set -euo pipefail
    unset CC CXX CFLAGS CXXFLAGS
    cmake --preset psp-package "${@}"
    cmake --build --preset psp-package
    cmake --install build-psp-package
  ' bash \
  "-DBENNUGD_VERSION=${BENNUGD_VERSION}" \
  "-DBENNUGD_ZLIB_VERSION=${ZLIB_VERSION:-1.3.1}" \
  "-DBENNUGD_LIBPNG_VERSION=${LIBPNG_VERSION:-1.6.47}"
