# shellcheck shell=bash
# Sourced by scripts/build.sh.

echo "image: ${IMAGE}"
echo "preset: xbox360-host + xbox360-powerpc"
echo "version: ${BENNUGD_VERSION}"
scrub_fetchcontent "${ROOT}/build-xbox360-host/_deps"
scrub_fetchcontent "${ROOT}/build-xbox360-powerpc/_deps"
mkdir -p "${ROOT}/build-xbox360-powerpc/_deps"
prefetch_github_archive "${ROOT}/build-xbox360-powerpc/_deps/sdl3-src" \
  "https://github.com/libsdl-org/SDL/archive/refs/tags/${SDL3_REF:-release-3.4.14}.tar.gz"
prefetch_github_archive "${ROOT}/build-xbox360-powerpc/_deps/sdl3_mixer-src" \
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
    HOST_BUILD=/src/build-xbox360-host
    XBOX_BUILD=/src/build-xbox360-powerpc
    STAGE=/src/dist/xbox360-powerpc-static
    COMMON=(
      -DBENNUGD_VERSION="${BENNUGD_VERSION}"
      -DBENNUGD_ZLIB_VERSION="${ZLIB_VERSION}"
      -DBENNUGD_LIBPNG_VERSION="${LIBPNG_VERSION}"
      -DBENNUGD_SDL3_REF="${SDL3_REF}"
      -DBENNUGD_SDL3_MIXER_REF="${SDL3_MIXER_REF}"
    )
    cmake --preset xbox360-host "${COMMON[@]}"
    cmake --build --preset xbox360-host
    /src/ports/shared/scripts/compile-web-demos.sh "${HOST_BUILD}/core/bgdc/src/bgdc"
    cmake --preset xbox360-powerpc "${COMMON[@]}"
    cmake --build --preset xbox360-powerpc
    ELF="${XBOX_BUILD}/core/bgdi/src/bgdi.elf"
    ELF32="${XBOX_BUILD}/core/bgdi/src/bgdi.elf32"
    test -s "${ELF}"
    test -s "${ELF32}"
    rm -rf "${STAGE}"
    mkdir -p "${STAGE}"
    cmake --install "${XBOX_BUILD}" --prefix "${STAGE}"
    cp "${ELF}" "${STAGE}/bgdi.elf"
    cp "${ELF32}" "${STAGE}/xenon.elf"
    cp /src/ports/shared/assets/demos/*.dcb "${STAGE}/"
    cp /src/ports/shared/assets/demos/hello.dcb "${STAGE}/main.dcb"
    cp /src/ports/xbox360/assets/key2joy.cfg "${STAGE}/key2joy.cfg"
    bash /src/scripts/generate-install-md.sh \
      "bennugd64-${BENNUGD_VERSION}-xbox360-powerpc-static" "${STAGE}"
    test -s "${STAGE}/xenon.elf"
    test -s "${STAGE}/main.dcb"
    test -s "${STAGE}/INSTALL.md"
  '
