# shellcheck shell=bash
# Sourced by scripts/build.sh.

echo "image: ${IMAGE}"
echo "preset: pandora-host + pandora-arm"
echo "version: ${BENNUGD_VERSION}"
scrub_fetchcontent "${ROOT}/build-pandora-host/_deps"
scrub_fetchcontent "${ROOT}/build-pandora-arm/_deps"
mkdir -p "${ROOT}/build-pandora-arm/_deps"
prefetch_github_archive "${ROOT}/build-pandora-arm/_deps/libpng-src" \
  "https://github.com/pnggroup/libpng/archive/refs/tags/v${LIBPNG_VERSION:-1.6.47}.tar.gz"
prefetch_github_archive "${ROOT}/build-pandora-arm/_deps/sdl3-src" \
  "https://github.com/libsdl-org/SDL/archive/refs/tags/${SDL3_REF:-release-3.4.14}.tar.gz"
prefetch_github_archive "${ROOT}/build-pandora-arm/_deps/sdl3_mixer-src" \
  "https://github.com/libsdl-org/SDL_mixer/archive/refs/tags/${SDL3_MIXER_REF:-release-3.2.4}.tar.gz"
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
  "${IMAGE}" \
  bash -c 'set -euo pipefail
    unset CC CXX CFLAGS CXXFLAGS
    test -x /opt/openpandora/bin/arm-angstrom-linux-gnueabi-gcc
    HOST_BUILD=/src/build-pandora-host
    PND_BUILD=/src/build-pandora-arm
    PNDDIR=/src/build-pandora-pnd
    STAGE=/src/dist/pandora-arm-static
    FETCH_DIR="${HOST_BUILD}/_deps"
    COMMON=(
      -DBENNUGD_VERSION="${BENNUGD_VERSION}"
      -DBENNUGD_ZLIB_VERSION="${ZLIB_VERSION}"
      -DBENNUGD_LIBPNG_VERSION="${LIBPNG_VERSION}"
      -DBENNUGD_SDL3_REF="${SDL3_REF}"
      -DBENNUGD_SDL3_MIXER_REF="${SDL3_MIXER_REF}"
    )
    cmake --preset pandora-host "${COMMON[@]}"
    cmake --build --preset pandora-host
    /src/ports/shared/scripts/compile-web-demos.sh "${HOST_BUILD}/core/bgdc/src/bgdc"
    cmake --preset pandora-arm \
      "${COMMON[@]}" \
      -DFETCHCONTENT_SOURCE_DIR_ZLIB="${FETCH_DIR}/zlib-src" \
      -DFETCHCONTENT_SOURCE_DIR_LIBPNG="${PND_BUILD}/_deps/libpng-src" \
      -DFETCHCONTENT_SOURCE_DIR_SDL3="${PND_BUILD}/_deps/sdl3-src" \
      -DFETCHCONTENT_SOURCE_DIR_SDL3_MIXER="${PND_BUILD}/_deps/sdl3_mixer-src"
    cmake --build --preset pandora-arm
    BGDI="${PND_BUILD}/core/bgdi/src/bgdi"
    test -s "${BGDI}"
    rm -rf "${PNDDIR}"
    mkdir -p "${PNDDIR}" "${STAGE}"
    cp "${BGDI}" "${PNDDIR}/bgdi"
    chmod +x "${PNDDIR}/bgdi"
    cp /src/ports/shared/assets/demos/*.dcb "${PNDDIR}/"
    cp /src/ports/shared/assets/demos/hello.dcb "${PNDDIR}/main.dcb"
    cp /src/ports/pandora/assets/PXML.xml "${PNDDIR}/PXML.xml"
    PND="${STAGE}/bennugd64.pnd"
    mksquashfs "${PNDDIR}" "${PND}" -all-root -noappend -no-xattrs
    cmake --install "${PND_BUILD}" --prefix "${STAGE}"
    cp "${BGDI}" "${STAGE}/bgdi"
    cp "${PNDDIR}/"* "${STAGE}/" 2>/dev/null || true
    test -s "${STAGE}/bennugd64.pnd"
    test -s "${STAGE}/bgdi"
  '
