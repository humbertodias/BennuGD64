# shellcheck shell=bash
# Sourced by scripts/build.sh.

case "${SECOND}" in
  static|shared|device)
    PACKAGE_PRESET="${PLATFORM}-package"
    configure_apple_sdk device
    ;;
  simulator)
    if [[ "${NATIVE_APPLE_SIM}" == 1 ]]; then
      PACKAGE_PRESET="${PLATFORM}-simulator-package"
      exec cmake "-DPRESET=${PACKAGE_PRESET}" "-DBUILD_DIR=build-${PACKAGE_PRESET}" \
        -DBUILD_CONFIG=Debug -P "${ROOT}/ports/shared/cmake/BuildPreset.cmake"
    fi
    PACKAGE_PRESET="${PLATFORM}-simulator-cross-package"
    configure_apple_sdk simulator
    ;;
  *) echo "${USAGE}" >&2; exit 1 ;;
esac

PACKAGE_DOCKER_ARGS=(-e BENNUGD_BUNDLE_IDENTIFIER -e BENNUGD_BUNDLE_NAME
  -e "${SDK_ENV}=${SDK_PATH}" -e "CROSS_SDKROOT=${SDK_PATH}")
PACKAGE_CMAKE_ARGS=()
