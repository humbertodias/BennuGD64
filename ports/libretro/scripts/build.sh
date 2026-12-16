# shellcheck shell=bash
# Sourced by scripts/build.sh.

PACKAGE_ARGS=("-DPRESET=${PRESET}" "-DBUILD_DIR=${BUILD_DIR}" "-DSTAGE=${STAGE}")
PACKAGE_DOCKER_ARGS=()
case "${PLATFORM}" in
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
if [[ -n "${SDK_ENV}" ]]; then
  PACKAGE_DOCKER_ARGS+=(-e "${SDK_ENV}=${SDK_PATH}" -e "CROSS_SDKROOT=${SDK_PATH}" -e "SDKROOT=${SDK_PATH}")
fi

"${DOCKER_RUN[@]}" \
  -e BENNUGD_VERSION -e ZLIB_VERSION -e LIBPNG_VERSION \
  -e SDL3_REF -e SDL3_SWITCH_REF -e SDL3_MIXER_REF \
  ${PACKAGE_DOCKER_ARGS[@]+"${PACKAGE_DOCKER_ARGS[@]}"} \
  "${IMAGE}" "${DOCKER_CMAKE_RUNNER[@]}" \
  ${DOCKER_CMAKE_ARGS[@]+"${DOCKER_CMAKE_ARGS[@]}"} \
  "${PACKAGE_ARGS[@]}" -P /src/ports/shared/cmake/BuildPreset.cmake
