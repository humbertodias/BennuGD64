# shellcheck shell=bash
# Sourced by scripts/build.sh.

echo "image: ${IMAGE}"
echo "preset: ${PRESET:-wasm-libretro (emcmake)}"
echo "version: ${BENNUGD_VERSION}"
rm -f "${ROOT}/${BUILD_DIR#/src/}/CMakeCache.txt"
rm -rf "${ROOT}/${BUILD_DIR#/src/}/CMakeFiles"
scrub_fetchcontent "${ROOT}/${BUILD_DIR#/src/}/_deps"
STAGE_HOST="${ROOT}/${STAGE#/src/}"
mkdir -p "${STAGE_HOST}" 2>/dev/null || true
DOCKER_RUN+=(--rm)
# Xbox static (and similar) create dist/ as root; -u then cannot mkdir siblings.
if [[ -d "${STAGE_HOST}" && -w "${STAGE_HOST}" ]]; then
  DOCKER_RUN+=(-u "$(id -u):$(id -g)")
fi
if [[ -n "${LIBRETRO_SDK_ENV}" ]]; then
  SDK_ROOT="/opt/apple/${LIBRETRO_SDK_NAME}.sdk"
  DOCKER_RUN+=(-e "${LIBRETRO_SDK_ENV}=${SDK_ROOT}" -e "CROSS_SDKROOT=${SDK_ROOT}" -e "SDKROOT=${SDK_ROOT}")
fi
"${DOCKER_RUN[@]}" \
  -v "${ROOT}:/src" \
  -w /src \
  -e HOME=/tmp \
  -e BENNUGD_VERSION="${BENNUGD_VERSION}" \
  -e BUILD_TYPE="${BUILD_TYPE:-Release}" \
  -e ZLIB_VERSION="${ZLIB_VERSION:-1.3.1}" \
  -e LIBPNG_VERSION="${LIBPNG_VERSION:-1.6.47}" \
  -e SDL3_REF="${SDL3_REF:-release-3.4.14}" \
  -e SDL3_SWITCH_REF="${SDL3_SWITCH_REF:-switch-sdl-3.4}" \
  -e SDL3_MIXER_REF="${SDL3_MIXER_REF:-release-3.2.4}" \
  -e ANDROID_API="${ANDROID_API:-28}" \
  -e PRESET="${PRESET}" \
  -e BUILD_DIR="${BUILD_DIR}" \
  -e STAGE="${STAGE}" \
  -e PLATFORM="${PLATFORM}" \
  "${IMAGE}" \
  bash -c 'set -euo pipefail
    unset CC CXX CFLAGS CXXFLAGS 2>/dev/null || true
    COMMON=(
      -DBENNUGD_VERSION="${BENNUGD_VERSION}"
      -DBENNUGD_ZLIB_VERSION="${ZLIB_VERSION}"
      -DBENNUGD_LIBPNG_VERSION="${LIBPNG_VERSION}"
      -DBENNUGD_SDL3_REF="${SDL3_REF}"
      -DBENNUGD_SDL3_MIXER_REF="${SDL3_MIXER_REF}"
    )
    if [[ "${PLATFORM}" == "switch" ]]; then
      COMMON+=(-DBENNUGD_SDL3_SWITCH_REF="${SDL3_SWITCH_REF}")
    fi
    if [[ "${PLATFORM}" == "wasm" ]]; then
      set +eu
      # shellcheck disable=SC1091
      source "${EMSDK}/emsdk_env.sh"
      set -euo pipefail
      export EM_CACHE="${HOME}/emscripten-cache"
      mkdir -p "${EM_CACHE}"
      emcmake cmake -S /src -B "${BUILD_DIR}" -G Ninja \
        -DCMAKE_BUILD_TYPE="${BUILD_TYPE}" \
        -DUSE_LIBDES=ON \
        -DBENNUGD_BUNDLE_DEPS=ON \
        -DSTATIC_MODULES=ON \
        -DINTERPRETER_ONLY=ON \
        -DBENNUGD_LIBRETRO=ON \
        "${COMMON[@]}"
      cmake --build "${BUILD_DIR}"
      cmake --install "${BUILD_DIR}" --prefix "${STAGE}"
      exit 0
    fi
    if command -v osxcross-conf >/dev/null; then
      eval "$(osxcross-conf)"
      export OSXCROSS_TARGET_DIR="${OSXCROSS_TARGET_DIR:-/opt/osxcross/target}"
      unset MACOSX_DEPLOYMENT_TARGET || true
      unset OSX_VERSION_MIN || true
      if [[ -n "${CROSS_SDKROOT:-}" ]]; then
        export SDKROOT="${CROSS_SDKROOT}"
      fi
    fi
    if [[ "${PLATFORM}" == "android" ]]; then
      test -n "${ANDROID_NDK:-}"
      COMMON+=(-DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM="android-${ANDROID_API}" -DANDROID_STL=c++_shared)
    fi
    cmake --preset "${PRESET}" "${COMMON[@]}"
    cmake --build --preset "${PRESET}"
    mkdir -p "${STAGE}"
    cmake --install "${BUILD_DIR}" --prefix "${STAGE}"
    CORE=""
    for cand in \
      "${BUILD_DIR}/bennugd_libretro.so" \
      "${BUILD_DIR}/bennugd_libretro.dll" \
      "${BUILD_DIR}/bennugd_libretro.dylib" \
      "${BUILD_DIR}/bennugd_libretro.a" \
      "${BUILD_DIR}/bennugd_libretro.lib"
    do
      if [[ -f "${cand}" ]]; then
        CORE="${cand}"
        break
      fi
    done
    if [[ -z "${CORE}" ]]; then
      CORE="$(find "${BUILD_DIR}" \( \
        -name bennugd_libretro.so -o -name bennugd_libretro.dll \
        -o -name bennugd_libretro.dylib -o -name bennugd_libretro.a \
        -o -name bennugd_libretro.lib \) ! -path '*/CMakeFiles/*' | head -n 1 || true)"
    fi
    test -n "${CORE}"
    test -s "${CORE}"
    cp -f "${CORE}" "${STAGE}/"
    cp -f /src/ports/libretro/src/bennugd_libretro.info "${STAGE}/"
    bash /src/scripts/generate-install-md.sh \
      "bennugd64-${BENNUGD_VERSION}-$(basename "${STAGE}")" "${STAGE}"
    test -s "${STAGE}/$(basename "${CORE}")"
    test -s "${STAGE}/INSTALL.md"
    if [[ "${PLATFORM}" == "macos" ]]; then
      bash /src/ports/macos/scripts/codesign.sh "${STAGE}"
    fi
  '
