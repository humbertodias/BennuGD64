# shellcheck shell=bash
# Sourced by scripts/build.sh.

echo "image: ${IMAGE}"
echo "preset: zeebo-host + zeebo-arm"
echo "version: ${BENNUGD_VERSION}"
scrub_fetchcontent "${ROOT}/build-zeebo-host/_deps"
scrub_fetchcontent "${ROOT}/build-zeebo-arm/_deps"
rm -f "${ROOT}/build-zeebo-arm/CMakeCache.txt"
rm -rf "${ROOT}/build-zeebo-arm/CMakeFiles"
mkdir -p "${ROOT}/build-zeebo-arm/_deps"
prefetch_github_archive "${ROOT}/build-zeebo-arm/_deps/libpng-src" \
  "https://github.com/pnggroup/libpng/archive/refs/tags/v${LIBPNG_VERSION:-1.6.47}.tar.gz"
prefetch_github_archive "${ROOT}/build-zeebo-arm/_deps/sdl3-src" \
  "https://github.com/libsdl-org/SDL/archive/refs/tags/${SDL3_REF:-release-3.4.14}.tar.gz"
prefetch_github_archive "${ROOT}/build-zeebo-arm/_deps/sdl3_mixer-src" \
  "https://github.com/libsdl-org/SDL_mixer/archive/refs/tags/${SDL3_MIXER_REF:-release-3.2.4}.tar.gz"
ELF2MOD_X="${ROOT}/build-zeebo-arm/elf2mod.x"
if [[ -n "${ZEEBO_TOOLSET:-}" && -f "${ZEEBO_TOOLSET}/bin/elf2mod/src/gnu/elf2mod.x" ]]; then
  ELF2MOD_X="${ZEEBO_TOOLSET}/bin/elf2mod/src/gnu/elf2mod.x"
  echo "elf2mod script: ${ZEEBO_TOOLSET}"
else
  "${DOCKER_RUN[@]}" --rm "${IMAGE}" \
    cat /opt/brew-toolset/bin/elf2mod/src/gnu/elf2mod.x \
    > "${ELF2MOD_X}"
fi
python3 "${ROOT}/ports/zeebo/scripts/zeebo-elf2mod-script.py" \
  "${ELF2MOD_X}" \
  "${ROOT}/build-zeebo-arm/elf2mod-zeebo.x"
"${DOCKER_RUN[@]}" --rm \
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
  -e ZEEBO_TOOLCHAIN=/opt/zeebo \
  -e ZEEBO_ELF2MOD_X=/src/build-zeebo-arm/elf2mod-zeebo.x \
  "${IMAGE}" \
  bash -c 'set -euo pipefail
    unset CC CXX CFLAGS CXXFLAGS
    test -x /opt/zeebo/bin/arm-none-eabi-gcc
    HOST_BUILD=/src/build-zeebo-host
    ZEEBO_BUILD=/src/build-zeebo-arm
    STAGE=/src/dist/zeebo-arm-static
    FETCH_DIR="${HOST_BUILD}/_deps"
    COMMON=(
      -DBENNUGD_VERSION="${BENNUGD_VERSION}"
      -DBENNUGD_ZLIB_VERSION="${ZLIB_VERSION}"
      -DBENNUGD_LIBPNG_VERSION="${LIBPNG_VERSION}"
      -DBENNUGD_SDL3_REF="${SDL3_REF}"
      -DBENNUGD_SDL3_MIXER_REF="${SDL3_MIXER_REF}"
    )
    cmake --preset zeebo-host "${COMMON[@]}"
    cmake --build --preset zeebo-host
    /src/ports/shared/scripts/compile-web-demos.sh "${HOST_BUILD}/core/bgdc/src/bgdc"
    ZEEBO_MOD=()
    if [[ -n "${ZEEBO_ELF2MOD_X:-}" ]]; then
      ZEEBO_MOD=(-DZEEBO_ELF2MOD_X="${ZEEBO_ELF2MOD_X}")
    fi
    cmake --preset zeebo-arm \
      "${COMMON[@]}" \
      "${ZEEBO_MOD[@]}" \
      -DFETCHCONTENT_SOURCE_DIR_ZLIB="${FETCH_DIR}/zlib-src" \
      -DFETCHCONTENT_SOURCE_DIR_LIBPNG="${ZEEBO_BUILD}/_deps/libpng-src" \
      -DFETCHCONTENT_SOURCE_DIR_SDL3="${ZEEBO_BUILD}/_deps/sdl3-src" \
      -DFETCHCONTENT_SOURCE_DIR_SDL3_MIXER="${ZEEBO_BUILD}/_deps/sdl3_mixer-src"
    cmake --build --preset zeebo-arm
    ELF="${ZEEBO_BUILD}/core/bgdi/src/bgdi.elf"
    test -s "${ELF}"
    arm-none-eabi-readelf -h "${ELF}" | grep -q "little endian"
    rm -rf "${STAGE}"
    mkdir -p "${STAGE}"
    cmake --install "${ZEEBO_BUILD}" --prefix "${STAGE}"
    cp "${ELF}" "${STAGE}/bgdi.elf"
    cp /src/ports/shared/assets/demos/*.dcb "${STAGE}/"
    cp /src/ports/shared/assets/demos/hello.dcb "${STAGE}/main.dcb"
    bash /src/scripts/generate-install-md.sh \
      "bennugd64-${BENNUGD_VERSION}-zeebo-arm-static" "${STAGE}"
    test -s "${STAGE}/bgdi.elf"
    test -s "${STAGE}/main.dcb"
    test -s "${STAGE}/INSTALL.md"
  '
python3 "${ROOT}/ports/zeebo/scripts/zeebo-elf2mod-prep.py" \
  "${ROOT}/dist/zeebo-arm-static/bgdi.elf" \
  "${ROOT}/build-zeebo-arm/bgdi.modin.elf"
ZEEBO_STAGE="${ROOT}/dist/zeebo-arm-static"
mkdir -p "${ZEEBO_STAGE}/mif" "${ZEEBO_STAGE}/mod/bgdi/udata"
cp "${ROOT}/ports/zeebo/assets/bgdi.mif" "${ZEEBO_STAGE}/mif/bgdi.mif"
cp "${ZEEBO_STAGE}/main.dcb" "${ZEEBO_STAGE}/mod/bgdi/main.dcb"
cp "${ROOT}/ports/zeebo/assets/key2joy.cfg" "${ZEEBO_STAGE}/mod/bgdi/key2joy.cfg"
if [[ -n "${ZEEBO_TOOLSET:-}" && -f "${ZEEBO_TOOLSET}/bin/elf2mod.exe" ]]; then
  DOCKER_RUN+=(-v "${ZEEBO_TOOLSET}:/opt/brew-toolset:ro")
fi
"${DOCKER_RUN[@]}" --rm \
  -v "${ZEEBO_STAGE}:/stage" \
  -v "${ROOT}/build-zeebo-arm:/work" \
  -e WINEDEBUG=-all \
  "${IMAGE}" \
  bash -lc "test -x /opt/brew-toolset/bin/elf2mod.exe && wine /opt/brew-toolset/bin/elf2mod.exe -output /stage/mod/bgdi/bgdi.mod /work/bgdi.modin.elf && chown $(id -u):$(id -g) /stage/mod/bgdi/bgdi.mod"
test -s "${ZEEBO_STAGE}/mif/bgdi.mif"
test -s "${ZEEBO_STAGE}/mod/bgdi/bgdi.mod"
test -s "${ZEEBO_STAGE}/mod/bgdi/main.dcb"
bash "${ROOT}/scripts/generate-install-md.sh" \
  "bennugd64-${BENNUGD_VERSION}-zeebo-arm-static" "${ROOT}/dist/zeebo-arm-static"
