# shellcheck shell=bash
# Sourced by scripts/build.sh.

PACKAGE_ARGS=("-DPRESET=${PRESET}" "-DBUILD_DIR=${BUILD_DIR}" "-DSTAGE=${STAGE}")
PACKAGE_DOCKER_ARGS=()
case "${PLATFORM}" in
  wasm)
    PACKAGE_ARGS+=(-DCONFIGURE_WRAPPER=emcmake "-DCONFIGURE_OPTIONS=-DCMAKE_BUILD_TYPE=${BUILD_TYPE:-Release}")
    PACKAGE_DOCKER_ARGS+=(-e EM_CACHE=/tmp/emscripten-cache)
    ;;
  android)
    PACKAGE_ARGS+=("-DCONFIGURE_OPTIONS=-DANDROID_PLATFORM=android-${ANDROID_API:-28}")
    ;;
  macos)
    PACKAGE_ARGS+=(-DCODESIGN=ON)
    ;;
esac

STAGE_HOST="${ROOT}/${STAGE#/src/}"
mkdir -p "${STAGE_HOST}" 2>/dev/null || true
# Earlier builds may have created the destination as root.
if [[ -d "${STAGE_HOST}" && -w "${STAGE_HOST}" ]]; then
  PACKAGE_DOCKER_ARGS+=(-u "$(id -u):$(id -g)")
fi
if [[ -n "${LIBRETRO_SDK_ENV}" ]]; then
  SDK_ROOT="/opt/apple/${LIBRETRO_SDK_NAME}.sdk"
  PACKAGE_DOCKER_ARGS+=(-e "${LIBRETRO_SDK_ENV}=${SDK_ROOT}" -e "CROSS_SDKROOT=${SDK_ROOT}" -e "SDKROOT=${SDK_ROOT}")
fi

"${DOCKER_RUN[@]}" --rm -v "${ROOT}:/src" -w /src -e HOME=/tmp \
  -e PLATFORM="${PLATFORM}" -e BENNUGD_VERSION -e ZLIB_VERSION -e LIBPNG_VERSION \
  -e SDL3_REF -e SDL3_SWITCH_REF -e SDL3_MIXER_REF \
  ${PACKAGE_DOCKER_ARGS[@]+"${PACKAGE_DOCKER_ARGS[@]}"} \
  "${IMAGE}" bash -c '
    set -eo pipefail
    if [[ "${PLATFORM}" == wasm ]]; then
      source "${EMSDK}/emsdk_env.sh" || exit
    elif command -v osxcross-conf >/dev/null; then
      eval "$(osxcross-conf)"
      export OSXCROSS_TARGET_DIR="${OSXCROSS_TARGET_DIR:-/opt/osxcross/target}"
      unset MACOSX_DEPLOYMENT_TARGET OSX_VERSION_MIN
      if [[ -n "${CROSS_SDKROOT:-}" ]]; then
        export SDKROOT="${CROSS_SDKROOT}"
      fi
    fi
    unset CC CXX CFLAGS CXXFLAGS
    exec cmake "$@"
  ' bash "${PACKAGE_ARGS[@]}" -P /src/ports/shared/cmake/BuildPreset.cmake
