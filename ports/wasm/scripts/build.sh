# shellcheck shell=bash
# Sourced by scripts/build.sh.

echo "image: ${IMAGE}"
echo "preset: wasm-host + emcmake + wasi"
echo "version: ${BENNUGD_VERSION}"
scrub_fetchcontent "${ROOT}/build-host/_deps"
docker run --rm \
  -u "$(id -u):$(id -g)" \
  -v "${ROOT}:/src" \
  -w /src \
  -e HOME=/tmp \
  -e BENNUGD_VERSION="${BENNUGD_VERSION}" \
  -e BUILD_TYPE="${BUILD_TYPE:-Release}" \
  -e ZLIB_VERSION="${ZLIB_VERSION:-1.3.1}" \
  -e LIBPNG_VERSION="${LIBPNG_VERSION:-1.6.47}" \
  -e SDL3_REF="${SDL3_REF:-release-3.4.14}" \
  -e SDL3_MIXER_REF="${SDL3_MIXER_REF:-release-3.2.4}" \
  -e WASI_SDK_VERSION="${WASI_SDK_VERSION:-33}" \
  -e WASI_SDK_VERSION_FULL="${WASI_SDK_VERSION_FULL:-33.0}" \
  "${IMAGE}" \
  bash -c 'set -euo pipefail
    set +eu
    # shellcheck disable=SC1091
    source "${EMSDK}/emsdk_env.sh"
    set -euo pipefail
    unset CC CXX CFLAGS CXXFLAGS
    export EM_CACHE="${HOME}/emscripten-cache"
    mkdir -p "${EM_CACHE}"
    HOST_BUILD=/src/build-host
    WASM_BUILD=/src/build-wasm
    STAGE=/src/dist/web-wasm32-static
    FETCH_DIR="${HOST_BUILD}/_deps"
    COMMON=(
      -DBENNUGD_VERSION="${BENNUGD_VERSION}"
      -DBENNUGD_ZLIB_VERSION="${ZLIB_VERSION}"
      -DBENNUGD_LIBPNG_VERSION="${LIBPNG_VERSION}"
      -DBENNUGD_SDL3_REF="${SDL3_REF}"
      -DBENNUGD_SDL3_MIXER_REF="${SDL3_MIXER_REF}"
    )
    emcc -v
    cmake --preset wasm-host \
      "${COMMON[@]}" \
      -DFETCHCONTENT_BASE_DIR="${FETCH_DIR}"
    cmake --build --preset wasm-host
    /src/ports/shared/scripts/compile-web-demos.sh "${HOST_BUILD}/core/bgdc/src/bgdc"
    # Drop a cache from a previous EMSDK layout (/opt/emsdk vs /emsdk).
    rm -f "${WASM_BUILD}/CMakeCache.txt"
    rm -rf "${WASM_BUILD}/CMakeFiles"
    emcmake cmake -S /src -B "${WASM_BUILD}" -G Ninja \
      -DCMAKE_BUILD_TYPE="${BUILD_TYPE}" \
      -DUSE_LIBDES=ON \
      -DBENNUGD_BUNDLE_DEPS=ON \
      -DSTATIC_MODULES=ON \
      -DINTERPRETER_ONLY=ON \
      "${COMMON[@]}" \
      -DFETCHCONTENT_BASE_DIR="${WASM_BUILD}/_deps" \
      -DFETCHCONTENT_SOURCE_DIR_ZLIB="${FETCH_DIR}/zlib-src"
    cmake --build "${WASM_BUILD}" --target bgdi
    unset CC CXX CFLAGS CXXFLAGS CMAKE_TOOLCHAIN_FILE
    # Drop a failed/wrong-arch cache (e.g. x86_64 wasi-sdk on arm64 OrbStack).
    rm -f /src/build-wasi/CMakeCache.txt
    rm -rf /src/build-wasi/CMakeFiles
    cmake --preset wasi \
      "${COMMON[@]}" \
      -DBENNUGD_WASI_SDK_VERSION="${WASI_SDK_VERSION:-33}" \
      -DBENNUGD_WASI_SDK_VERSION_FULL="${WASI_SDK_VERSION_FULL:-33.0}" \
      -DFETCHCONTENT_BASE_DIR=/src/build-wasi/_deps \
      -DFETCHCONTENT_SOURCE_DIR_ZLIB="${FETCH_DIR}/zlib-src"
    cmake --build --preset wasi
    SRC="${WASM_BUILD}/core/bgdi/src"
    mkdir -p "${STAGE}/ide" "${STAGE}/samples"
    cp "${SRC}/bgdi.html" "${STAGE}/index.html"
    cp "${SRC}/bgdi.html" "${SRC}/bgdi.js" "${SRC}/bgdi.wasm" "${SRC}/bgdi.data" "${STAGE}/"
    cp /src/build-wasi/core/bgdc/src/bgdc.wasm "${STAGE}/bgdc.wasm"
    cp -a /src/ports/wasm/ide/. "${STAGE}/ide/"
    cp /src/ports/shared/assets/demos/*.prg "${STAGE}/samples/"
    cp /src/README.md "${STAGE}/"
    cp "${WASM_BUILD}/BUILD_INFO.txt" "${STAGE}/"
    cp "${SRC}/bgdi.wasm.map" "${STAGE}/" 2>/dev/null || true
    cp "${SRC}/bgdi.js.map" "${STAGE}/" 2>/dev/null || true
    test -s "${STAGE}/index.html"
    test -s "${STAGE}/bgdi.html"
    test -s "${STAGE}/bgdi.js"
    test -s "${STAGE}/bgdi.wasm"
    test -s "${STAGE}/bgdi.data"
    test -s "${STAGE}/bgdc.wasm"
    test -s "${STAGE}/ide/index.html"
    test -s "${STAGE}/samples/hello.prg"
  '
