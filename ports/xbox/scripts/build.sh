# shellcheck shell=bash
# Sourced by scripts/build.sh.

echo "image: ${IMAGE}"
echo "preset: xbox-host + xbox-i386"
echo "version: ${BENNUGD_VERSION}"
scrub_fetchcontent "${ROOT}/build-xbox-host/_deps"
scrub_fetchcontent "${ROOT}/build-xbox-i386/_deps"
mkdir -p "${ROOT}/build-xbox-i386/_deps"
prefetch_github_archive "${ROOT}/build-xbox-i386/_deps/sdl3-src" \
  "https://github.com/libsdl-org/SDL/archive/refs/tags/${SDL3_REF:-release-3.4.14}.tar.gz"
prefetch_github_archive "${ROOT}/build-xbox-i386/_deps/sdl3_mixer-src" \
  "https://github.com/libsdl-org/SDL_mixer/archive/refs/tags/${SDL3_MIXER_REF:-release-3.2.4}.tar.gz"
"${DOCKER_RUN[@]}" --rm \
  -v "${ROOT}:/src" \
  -w /src \
  -e HOME=/tmp \
  -e NXDK_DIR=/usr/src/nxdk \
  -e BENNUGD_VERSION="${BENNUGD_VERSION}" \
  -e SDL3_REF="${SDL3_REF:-release-3.4.14}" \
  -e SDL3_MIXER_REF="${SDL3_MIXER_REF:-release-3.2.4}" \
  "${IMAGE}" \
  /bin/bash -lc '
    set -euo pipefail
    eval "$($NXDK_DIR/bin/activate -s)"
    HOST_BUILD=/src/build-xbox-host
    XBOX_BUILD=/src/build-xbox-i386
    STAGE=/src/dist/xbox-i386-static
    rm -rf "${STAGE}"
    mkdir -p "${STAGE}"

    cmake --preset xbox-host -DBENNUGD_VERSION="${BENNUGD_VERSION}"
    cmake --build --preset xbox-host
    /src/ports/shared/scripts/compile-web-demos.sh "${HOST_BUILD}/core/bgdc/src/bgdc"

    rm -f "${XBOX_BUILD}/CMakeCache.txt"
    cmake --preset xbox-i386 \
      -DBENNUGD_VERSION="${BENNUGD_VERSION}" \
      -DSDL_THREADS=ON \
      -DWINDOWS=ON \
      -DCMAKE_RC_COMPILER=/usr/bin/llvm-rc
    cmake --build --preset xbox-i386

    cmake --install "${XBOX_BUILD}" --prefix "${STAGE}"
    XBE="${XBOX_BUILD}/core/bgdi/src/default.xbe"
    if [[ ! -s "${XBE}" ]]; then
      XBE="$(find "${XBOX_BUILD}" -name default.xbe | head -n 1)"
    fi
    test -n "${XBE}"
    test -s "${XBE}"
    cp "${XBE}" "${STAGE}/default.xbe"
    cp /src/ports/shared/assets/demos/hello.dcb "${STAGE}/main.dcb"
    cp /src/ports/xbox/assets/key2joy.cfg "${STAGE}/key2joy.cfg"
    test -s "${STAGE}/main.dcb"
    test -s "${STAGE}/key2joy.cfg"

    # xemu boots XISOs; extract-xiso ships with nxdk.
    XISO_DIR=/src/build-xbox-xiso
    EXTRACT_XISO="${NXDK_DIR}/tools/extract-xiso/build/extract-xiso"
    test -x "${EXTRACT_XISO}"
    rm -rf "${XISO_DIR}"
    mkdir -p "${XISO_DIR}"
    cp "${STAGE}/default.xbe" "${XISO_DIR}/default.xbe"
    cp "${STAGE}/main.dcb" "${XISO_DIR}/main.dcb"
    cp "${STAGE}/key2joy.cfg" "${XISO_DIR}/key2joy.cfg"
    "${EXTRACT_XISO}" -q -c "${XISO_DIR}" "${STAGE}/bennugd64.iso"
    test -s "${STAGE}/bennugd64.iso"

    bash /src/scripts/generate-install-md.sh \
      "bennugd64-${BENNUGD_VERSION}-xbox-i386-static" "${STAGE}"
    test -s "${STAGE}/default.xbe"
    test -s "${STAGE}/main.dcb"
    test -s "${STAGE}/bennugd64.iso"
    test -s "${STAGE}/INSTALL.md"
  '
