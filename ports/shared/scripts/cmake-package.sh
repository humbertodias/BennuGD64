# shellcheck shell=bash
# Sourced by platform launchers after selecting a CMake preset.

PACKAGE_PRESET="${PACKAGE_PRESET:-${PLATFORM}-package}"
if [[ -z "${PACKAGE_RUNNER[0]:-}" ]]; then
  PACKAGE_RUNNER=(cmake -E env --unset=CC --unset=CXX --unset=CFLAGS --unset=CXXFLAGS cmake)
fi

"${DOCKER_RUN[@]}" --rm \
  -u "$(id -u):$(id -g)" -v "${ROOT}:/src" -w /src -e HOME=/tmp \
  -e BENNUGD_VERSION -e ZLIB_VERSION -e LIBPNG_VERSION -e SDL3_REF -e SDL3_MIXER_REF \
  ${PACKAGE_DOCKER_ARGS[@]+"${PACKAGE_DOCKER_ARGS[@]}"} \
  "${IMAGE}" "${PACKAGE_RUNNER[@]}" \
  "-DPRESET=${PACKAGE_PRESET}" "-DBUILD_DIR=build-${PACKAGE_PRESET}" \
  ${PACKAGE_CMAKE_ARGS[@]+"${PACKAGE_CMAKE_ARGS[@]}"} -P /src/ports/shared/cmake/BuildPreset.cmake
