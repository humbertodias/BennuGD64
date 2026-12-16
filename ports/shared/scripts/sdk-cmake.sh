#!/usr/bin/env bash
set -eo pipefail

sdk="$1"
shift

case "${sdk}" in
  emscripten)
    export EM_CACHE=/tmp/emscripten-cache
    source "${EMSDK}/emsdk_env.sh" || exit
    ;;
  macos|osxcross)
    if command -v osxcross-conf >/dev/null; then
      config="$(osxcross-conf)"
      eval "${config}"
    fi
    # The standalone macOS toolchain keeps the deployment settings from osxcross.
    if [[ "${sdk}" == osxcross ]]; then
      export OSXCROSS_TARGET_DIR="${OSXCROSS_TARGET_DIR:-/opt/osxcross/target}"
      unset MACOSX_DEPLOYMENT_TARGET OSX_VERSION_MIN
      if [[ -n "${CROSS_SDKROOT:-}" ]]; then
        export SDKROOT="${CROSS_SDKROOT}"
      fi
    fi
    ;;
  *) printf 'Unknown CMake SDK: %s\n' "${sdk}" >&2; exit 1 ;;
esac

if [[ "${sdk}" != macos ]]; then
  unset CC CXX CFLAGS CXXFLAGS
fi
exec cmake "$@"
