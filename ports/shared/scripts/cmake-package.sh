# shellcheck shell=bash
# Run a standalone CMake preset with the selected Docker toolchain.

PACKAGE_PRESET="${PACKAGE_PRESET:-${PLATFORM}-package}"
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
if [[ -z "${PACKAGE_RUNNER[0]:-}" ]]; then
  PACKAGE_RUNNER=("${DOCKER_CMAKE_RUNNER[@]}")
fi

"${DOCKER_RUN[@]}" -u "$(id -u):$(id -g)" \
  -e BENNUGD_VERSION -e ZLIB_VERSION -e LIBPNG_VERSION -e SDL3_REF -e SDL3_MIXER_REF \
  ${PACKAGE_DOCKER_ARGS[@]+"${PACKAGE_DOCKER_ARGS[@]}"} \
  "${IMAGE}" "${PACKAGE_RUNNER[@]}" \
  "-DPRESET=${PACKAGE_PRESET}" "-DBUILD_DIR=build-${PACKAGE_PRESET}" \
  ${DOCKER_CMAKE_ARGS[@]+"${DOCKER_CMAKE_ARGS[@]}"} \
  ${PACKAGE_CMAKE_ARGS[@]+"${PACKAGE_CMAKE_ARGS[@]}"} -P /src/ports/shared/cmake/BuildPreset.cmake
