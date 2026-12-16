# shellcheck shell=bash
# Run the selected CMake preset in the port's Docker toolchain.

PACKAGE_USER_ARGS=(-u "$(id -u):$(id -g)")
if [[ "${IS_LIBRETRO}" == "1" ]]; then
  PACKAGE_PRESET="${PRESET}"
  PACKAGE_BUILD_DIR="${BUILD_DIR}"
  PACKAGE_RUNNER=("${DOCKER_CMAKE_RUNNER[@]}")
  PACKAGE_CMAKE_ARGS=("-DSTAGE=${STAGE}")
  PACKAGE_DOCKER_ARGS=(-e SDL3_SWITCH_REF)
  case "${PLATFORM}" in
    android) PACKAGE_CMAKE_ARGS+=("-DCONFIGURE_OPTIONS=-DANDROID_PLATFORM=android-${ANDROID_API:-28}") ;;
    macos) PACKAGE_CMAKE_ARGS+=(-DCODESIGN=ON) ;;
  esac
  if [[ -n "${SDK_ENV}" ]]; then
    PACKAGE_DOCKER_ARGS+=(-e "${SDK_ENV}=${SDK_PATH}" -e "CROSS_SDKROOT=${SDK_PATH}" -e "SDKROOT=${SDK_PATH}")
  fi

  STAGE_HOST="${ROOT}/${STAGE#/src/}"
  mkdir -p "${STAGE_HOST}" 2>/dev/null || true
  # Earlier builds may have created the destination as root.
  if [[ ! -d "${STAGE_HOST}" || ! -w "${STAGE_HOST}" ]]; then
    PACKAGE_USER_ARGS=()
  fi
else
  PACKAGE_PRESET="${PACKAGE_PRESET:-${PLATFORM}-package}"
  PACKAGE_BUILD_DIR="build-${PACKAGE_PRESET}"
  case "${PLATFORM}" in
    dreamcast) PACKAGE_DOCKER_ARGS+=(-e SDL3_DREAMCAST_REF) ;;
    ps3) PACKAGE_DOCKER_ARGS+=(-e SDL3_PS3_REF) ;;
    ps4) PACKAGE_DOCKER_ARGS+=(-e DOTNET_SYSTEM_GLOBALIZATION_INVARIANT=1) ;;
    ps5)
      PACKAGE_DOCKER_ARGS+=(-e PS5_PAYLOAD_SDK=/opt/ps5-payload-sdk)
      PACKAGE_RUNNER=(cmake)
      ;;
    switch) PACKAGE_DOCKER_ARGS+=(-e SDL3_SWITCH_REF) ;;
    wasm) PACKAGE_DOCKER_ARGS+=(-e WASI_SDK_VERSION -e WASI_SDK_VERSION_FULL) ;;
    wii) PACKAGE_DOCKER_ARGS+=(-e SDL3_WII_REF) ;;
  esac
fi

if [[ -z "${PACKAGE_RUNNER[0]:-}" ]]; then
  PACKAGE_RUNNER=("${DOCKER_CMAKE_RUNNER[@]}")
fi

"${DOCKER_RUN[@]}" ${PACKAGE_USER_ARGS[@]+"${PACKAGE_USER_ARGS[@]}"} \
  -e BENNUGD_VERSION -e ZLIB_VERSION -e LIBPNG_VERSION -e SDL3_REF -e SDL3_MIXER_REF \
  ${PACKAGE_DOCKER_ARGS[@]+"${PACKAGE_DOCKER_ARGS[@]}"} \
  "${IMAGE}" "${PACKAGE_RUNNER[@]}" \
  "-DPRESET=${PACKAGE_PRESET}" "-DBUILD_DIR=${PACKAGE_BUILD_DIR}" \
  ${DOCKER_CMAKE_ARGS[@]+"${DOCKER_CMAKE_ARGS[@]}"} \
  ${PACKAGE_CMAKE_ARGS[@]+"${PACKAGE_CMAKE_ARGS[@]}"} -P /src/ports/shared/cmake/BuildPreset.cmake
