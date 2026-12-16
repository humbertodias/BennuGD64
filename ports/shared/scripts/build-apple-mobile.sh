# shellcheck shell=bash
# Sourced by scripts/build.sh.

case "${SECOND}" in
  static|shared|device) PACKAGE_PRESET="${PLATFORM}-package" ;;
  simulator)
    if [[ "${NATIVE_APPLE_SIM}" == 1 ]]; then
      PACKAGE_PRESET="${PLATFORM}-simulator-package"
      exec cmake "-DPRESET=${PACKAGE_PRESET}" "-DBUILD_DIR=build-${PACKAGE_PRESET}" \
        -DBUILD_CONFIG=Debug -P "${ROOT}/ports/shared/cmake/BuildPreset.cmake"
    fi
    PACKAGE_PRESET="${PLATFORM}-simulator-cross-package"
    ;;
  *) echo "${USAGE}" >&2; exit 1 ;;
esac

case "${PACKAGE_PRESET}" in
  ios-package) SDK_ENV=IPHONEOS_SDK; SDK_PATH=/opt/apple/iPhoneOS.sdk ;;
  ios-simulator-cross-package) SDK_ENV=IPHONESIMULATOR_SDK; SDK_PATH=/opt/apple/iPhoneSimulator.sdk ;;
  tvos-package) SDK_ENV=APPLETVOS_SDK; SDK_PATH=/opt/apple/AppleTVOS.sdk ;;
  tvos-simulator-cross-package) SDK_ENV=APPLETVSIMULATOR_SDK; SDK_PATH=/opt/apple/AppleTVSimulator.sdk ;;
esac
PACKAGE_DOCKER_ARGS=(-e BENNUGD_BUNDLE_IDENTIFIER -e BENNUGD_BUNDLE_NAME
  -e "${SDK_ENV}=${SDK_PATH}" -e "CROSS_SDKROOT=${SDK_PATH}")
PACKAGE_RUNNER=(bash -c '
  set -e
  unset CC CXX CFLAGS CXXFLAGS
  if command -v osxcross-conf >/dev/null; then eval "$(osxcross-conf)"; fi
  unset MACOSX_DEPLOYMENT_TARGET OSX_VERSION_MIN
  export OSXCROSS_TARGET_DIR="${OSXCROSS_TARGET_DIR:-/opt/osxcross/target}"
  export SDKROOT="${CROSS_SDKROOT}"
  exec cmake "$@"
' bash)
PACKAGE_CMAKE_ARGS=()
source "${ROOT}/ports/shared/scripts/cmake-package.sh"
