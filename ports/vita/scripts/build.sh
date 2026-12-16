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
    cmake --preset vita-package "${@}"
    cmake --build --preset vita-package
    cmake --install build-vita-package
  ' bash \
  "-DBENNUGD_VERSION=${BENNUGD_VERSION}" \
  "-DBENNUGD_ZLIB_VERSION=${ZLIB_VERSION:-1.3.1}" \
  "-DBENNUGD_LIBPNG_VERSION=${LIBPNG_VERSION:-1.6.47}" \
  "-DBENNUGD_SDL3_REF=${SDL3_REF:-release-3.4.14}" \
  "-DBENNUGD_SDL3_MIXER_REF=${SDL3_MIXER_REF:-release-3.2.4}"
