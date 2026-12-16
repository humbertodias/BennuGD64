# shellcheck shell=bash
# Sourced by scripts/build.sh.

case "${SECOND}" in
  static|shared|device|"") ;;
  simulator)
    if [[ "$(uname -s)" == "Darwin" ]]; then
    if ! command -v cmake >/dev/null 2>&1 || ! xcrun --find xcodebuild >/dev/null 2>&1; then
      echo "cmake and Xcode are required for ${PLATFORM} Simulator builds." >&2
      exit 1
    fi
    HOST_PRESET="${PLATFORM}-host"
    SIM_PRESET="${PLATFORM}-simulator"
    HOST_BUILD="${ROOT}/build-${PLATFORM}-host"
    SIM_BUILD="${ROOT}/build-${PLATFORM}-simulator"
    STAGE="${ROOT}/dist/${PLATFORM}-simulator-arm64-static"
    CONTENTS="${ROOT}/ports/${PLATFORM}/assets/contents"
    echo "preset: ${HOST_PRESET} + ${SIM_PRESET} (Xcode, not Docker)"
    echo "version: ${BENNUGD_VERSION}"
    rm -f "${HOST_BUILD}/CMakeCache.txt"
    rm -rf "${HOST_BUILD}/CMakeFiles"
    rm -f "${SIM_BUILD}/CMakeCache.txt"
    rm -rf "${SIM_BUILD}/CMakeFiles"
    scrub_fetchcontent "${HOST_BUILD}/_deps"
    scrub_fetchcontent "${SIM_BUILD}/_deps"
    COMMON=(
      -DBENNUGD_VERSION="${BENNUGD_VERSION}"
      -DBENNUGD_ZLIB_VERSION="${ZLIB_VERSION:-1.3.1}"
      -DBENNUGD_LIBPNG_VERSION="${LIBPNG_VERSION:-1.6.47}"
      -DBENNUGD_SDL3_REF="${SDL3_REF:-release-3.4.14}"
      -DBENNUGD_SDL3_MIXER_REF="${SDL3_MIXER_REF:-release-3.2.4}"
    )
    if [[ -n "${BENNUGD_BUNDLE_IDENTIFIER:-}" ]]; then
      COMMON+=(-DBENNUGD_BUNDLE_IDENTIFIER="${BENNUGD_BUNDLE_IDENTIFIER}")
    fi
    if [[ -n "${BENNUGD_BUNDLE_NAME:-}" ]]; then
      COMMON+=(-DBENNUGD_BUNDLE_NAME="${BENNUGD_BUNDLE_NAME}")
    fi
    cmake --preset "${HOST_PRESET}" "${COMMON[@]}"
    cmake --build --preset "${HOST_PRESET}"
    BGDC="${HOST_BUILD}/core/bgdc/src/bgdc"
    test -x "${BGDC}"
    "${ROOT}/ports/shared/scripts/compile-web-demos.sh" "${BGDC}"
    mkdir -p "${CONTENTS}"
    cp "${ROOT}/ports/shared/assets/demos/hello.dcb" "${CONTENTS}/main.dcb"
    cmake --preset "${SIM_PRESET}" "${COMMON[@]}"
    cmake --build --preset "${SIM_PRESET}"
    mkdir -p "${STAGE}"
    cmake --install "${SIM_BUILD}" --prefix "${STAGE}" --config Debug
    if [[ ! -f "${STAGE}/bgdi.app/bgdi" ]]; then
      APP=""
      for cand in \
        "${SIM_BUILD}/core/bgdi/src/Debug-appletvsimulator/bgdi.app" \
        "${SIM_BUILD}/core/bgdi/src/Debug-iphonesimulator/bgdi.app" \
        "${SIM_BUILD}/core/bgdi/src/Debug/bgdi.app"
      do
        if [[ -d "${cand}" ]]; then
          APP="${cand}"
          break
        fi
      done
      if [[ -z "${APP}" ]]; then
        APP="$(find "${SIM_BUILD}/core/bgdi" -name bgdi.app -type d | grep -v /CMakeFiles/ | head -n 1 || true)"
      fi
      test -n "${APP}"
      rm -rf "${STAGE}/bgdi.app"
      cp -R "${APP}" "${STAGE}/"
    fi
    test -d "${STAGE}/bgdi.app"
    test -f "${STAGE}/bgdi.app/bgdi"
    chmod +x "${STAGE}/bgdi.app/bgdi"
    test -s "${STAGE}/bgdi.app/main.dcb"
    cp "${ROOT}/ports/shared/scripts/apple/sim-install.sh" "${STAGE}/sim-install.sh"
    chmod +x "${STAGE}/sim-install.sh"
    echo "Install ${STAGE}/bgdi.app in the ${PLATFORM} Simulator."
    echo "If it opens and dies: bash ports/shared/scripts/apple/sim-install.sh ${STAGE}/bgdi.app"
    echo "dist/${PLATFORM}-arm64-static/bgdi.app is a device binary and will not run there."
    exit 0
    fi
    ;;
  *)
    echo "${USAGE}" >&2
    exit 1
    ;;
esac
HOST_PRESET="${PLATFORM}-host"
CROSS_PRESET="${PLATFORM}-arm64"
HOST_BUILD="/src/build-${PLATFORM}-host"
CROSS_BUILD="/src/build-${PLATFORM}-arm64"
STAGE="/src/dist/${PLATFORM}-arm64-static"
CONTENTS="/src/ports/${PLATFORM}/assets/contents"
SDK_ENV="APPLETVOS_SDK"
SDK_PATH="/opt/apple/AppleTVOS.sdk"
if [[ "${PLATFORM}" == "ios" ]]; then
  SDK_ENV="IPHONEOS_SDK"
  SDK_PATH="/opt/apple/iPhoneOS.sdk"
fi
if [[ "${SECOND}" == "simulator" ]]; then
  CROSS_PRESET="${PLATFORM}-simulator-arm64"
  CROSS_BUILD="/src/build-${PLATFORM}-simulator-arm64"
  STAGE="/src/dist/${PLATFORM}-simulator-arm64-static"
  SDK_ENV="APPLETVSIMULATOR_SDK"
  SDK_PATH="/opt/apple/AppleTVSimulator.sdk"
  if [[ "${PLATFORM}" == "ios" ]]; then
    SDK_ENV="IPHONESIMULATOR_SDK"
    SDK_PATH="/opt/apple/iPhoneSimulator.sdk"
  fi
fi
echo "image: ${IMAGE}"
echo "preset: ${HOST_PRESET} + ${CROSS_PRESET}"
echo "version: ${BENNUGD_VERSION}"
# Host configure on macOS stores /Users/... in the cache; Docker mounts the
# repo at /src (same as macos/wasm).
rm -f "${ROOT}/build-${PLATFORM}-host/CMakeCache.txt"
rm -rf "${ROOT}/build-${PLATFORM}-host/CMakeFiles"
rm -f "${ROOT}/${CROSS_BUILD#/src/}/CMakeCache.txt"
rm -rf "${ROOT}/${CROSS_BUILD#/src/}/CMakeFiles"
scrub_fetchcontent "${ROOT}/build-${PLATFORM}-host/_deps"
scrub_fetchcontent "${ROOT}/${CROSS_BUILD#/src/}/_deps"
docker run --rm \
  -u "$(id -u):$(id -g)" \
  -v "${ROOT}:/src" \
  -w /src \
  -e HOME=/tmp \
  -e BENNUGD_VERSION="${BENNUGD_VERSION}" \
  -e ZLIB_VERSION="${ZLIB_VERSION:-1.3.1}" \
  -e LIBPNG_VERSION="${LIBPNG_VERSION:-1.6.47}" \
  -e SDL3_REF="${SDL3_REF:-release-3.4.14}" \
  -e SDL3_MIXER_REF="${SDL3_MIXER_REF:-release-3.2.4}" \
  -e BENNUGD_BUNDLE_IDENTIFIER="${BENNUGD_BUNDLE_IDENTIFIER:-}" \
  -e BENNUGD_BUNDLE_NAME="${BENNUGD_BUNDLE_NAME:-}" \
  -e HOST_PRESET="${HOST_PRESET}" \
  -e CROSS_PRESET="${CROSS_PRESET}" \
  -e HOST_BUILD="${HOST_BUILD}" \
  -e CROSS_BUILD="${CROSS_BUILD}" \
  -e STAGE="${STAGE}" \
  -e CONTENTS="${CONTENTS}" \
  -e "${SDK_ENV}=${SDK_PATH}" \
  -e CROSS_SDKROOT="${SDK_PATH}" \
  -e SDKROOT="${SDK_PATH}" \
  "${IMAGE}" \
  bash -c 'set -euo pipefail
    unset CC CXX CFLAGS CXXFLAGS
    COMMON=(
      -DBENNUGD_VERSION="${BENNUGD_VERSION}"
      -DBENNUGD_ZLIB_VERSION="${ZLIB_VERSION}"
      -DBENNUGD_LIBPNG_VERSION="${LIBPNG_VERSION}"
      -DBENNUGD_SDL3_REF="${SDL3_REF}"
      -DBENNUGD_SDL3_MIXER_REF="${SDL3_MIXER_REF}"
    )
    if [[ -n "${BENNUGD_BUNDLE_IDENTIFIER:-}" ]]; then
      COMMON+=(-DBENNUGD_BUNDLE_IDENTIFIER="${BENNUGD_BUNDLE_IDENTIFIER}")
    fi
    if [[ -n "${BENNUGD_BUNDLE_NAME:-}" ]]; then
      COMMON+=(-DBENNUGD_BUNDLE_NAME="${BENNUGD_BUNDLE_NAME}")
    fi
    cmake --preset "${HOST_PRESET}" "${COMMON[@]}"
    cmake --build --preset "${HOST_PRESET}"
    BGDC="${HOST_BUILD}/core/bgdc/src/bgdc"
    test -x "${BGDC}"
    /src/ports/shared/scripts/compile-web-demos.sh "${BGDC}"
    mkdir -p "${CONTENTS}"
    cp /src/ports/shared/assets/demos/hello.dcb "${CONTENTS}/main.dcb"
    if command -v osxcross-conf >/dev/null; then
      eval "$(osxcross-conf)"
    fi
    export OSXCROSS_TARGET_DIR="${OSXCROSS_TARGET_DIR:-/opt/osxcross/target}"
    unset MACOSX_DEPLOYMENT_TARGET || true
    unset OSX_VERSION_MIN || true
    export SDKROOT="${CROSS_SDKROOT:-${SDKROOT:-}}"
    cmake --preset "${CROSS_PRESET}" "${COMMON[@]}"
    cmake --build --preset "${CROSS_PRESET}"
    mkdir -p "${STAGE}"
    cmake --install "${CROSS_BUILD}" --prefix "${STAGE}"
    if [[ ! -d "${STAGE}/bgdi.app" ]]; then
      APP=""
      for cand in \
        "${CROSS_BUILD}/core/bgdi/src/bgdi.app" \
        "${CROSS_BUILD}/core/bgdi/src/Release/bgdi.app"
      do
        if [[ -d "${cand}" ]]; then
          APP="${cand}"
          break
        fi
      done
      if [[ -z "${APP}" ]]; then
        APP="$(find "${CROSS_BUILD}/core/bgdi" -name bgdi.app -type d | grep -v /CMakeFiles/ | head -n 1 || true)"
      fi
      test -n "${APP}"
      cp -R "${APP}" "${STAGE}/"
    fi
    test -d "${STAGE}/bgdi.app"
    test -f "${STAGE}/bgdi.app/bgdi"
    chmod +x "${STAGE}/bgdi.app/bgdi"
    test -s "${STAGE}/bgdi.app/main.dcb"
    if [[ "${STAGE}" == *simulator* ]]; then
      cp /src/ports/shared/scripts/apple/sim-install.sh "${STAGE}/sim-install.sh"
      chmod +x "${STAGE}/sim-install.sh"
    fi
  '
test -d "${ROOT}/${STAGE#/src/}/bgdi.app"
if [[ "${SECOND}" == "simulator" ]]; then
  echo "Simulator .app: ${STAGE#/src/}/bgdi.app (osxcross). On a Mac: bash sim-install.sh (in the extracted folder)."
else
  echo "Device .app: dist/${PLATFORM}-arm64-static/bgdi.app (sign on a Mac)."
  echo "That binary is appletvos/iphoneos — it will not run in Simulator."
  echo "For Simulator: bash scripts/build.sh ${PLATFORM} simulator"
fi
