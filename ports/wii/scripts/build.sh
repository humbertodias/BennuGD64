# shellcheck shell=bash
# Sourced by scripts/build.sh.

echo "image: ${IMAGE}"
echo "preset: wii-host + wii-powerpc"
echo "version: ${BENNUGD_VERSION}"
scrub_fetchcontent "${ROOT}/build-wii-host/_deps"
scrub_fetchcontent "${ROOT}/build-wii-powerpc/_deps"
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
  -e SDL3_WII_REF="${SDL3_WII_REF:-fixes}" \
  -e SDL3_MIXER_REF="${SDL3_MIXER_REF:-release-3.2.4}" \
  "${IMAGE}" \
  bash -c 'set -euo pipefail
    unset CC CXX CFLAGS CXXFLAGS
    test -n "${DEVKITPRO:-}"
    test -x "${DEVKITPRO}/devkitPPC/bin/powerpc-eabi-gcc"
    HOST_BUILD=/src/build-wii-host
    WII_BUILD=/src/build-wii-powerpc
    APPDIR=/src/build-wii-app
    STAGE=/src/dist/wii-powerpc-static
    FETCH_DIR="${HOST_BUILD}/_deps"
    COMMON=(
      -DBENNUGD_VERSION="${BENNUGD_VERSION}"
      -DBENNUGD_ZLIB_VERSION="${ZLIB_VERSION}"
      -DBENNUGD_LIBPNG_VERSION="${LIBPNG_VERSION}"
      -DBENNUGD_SDL3_REF="${SDL3_REF}"
      -DBENNUGD_SDL3_WII_REF="${SDL3_WII_REF}"
      -DBENNUGD_SDL3_MIXER_REF="${SDL3_MIXER_REF}"
    )
    cmake --preset wii-host "${COMMON[@]}"
    cmake --build --preset wii-host
    /src/ports/shared/scripts/compile-web-demos.sh "${HOST_BUILD}/core/bgdc/src/bgdc"
    cmake --preset wii-powerpc \
      "${COMMON[@]}" \
      -DFETCHCONTENT_SOURCE_DIR_ZLIB="${FETCH_DIR}/zlib-src"
    cmake --build --preset wii-powerpc
    ELF=""
    for cand in \
      "${WII_BUILD}/core/bgdi/src/bgdi.elf" \
      "${WII_BUILD}/core/bgdi/src/bgdi"
    do
      if [[ -f "${cand}" ]]; then
        ELF="${cand}"
        break
      fi
    done
    if [[ -z "${ELF}" ]]; then
      ELF="$(find "${WII_BUILD}/core/bgdi" \( -type f -o -type l \) \( -name bgdi.elf -o -name bgdi \) | grep -v /CMakeFiles/ | head -n 1 || true)"
    fi
    test -n "${ELF}"
    test -s "${ELF}"
    ELF2DOL="$(command -v elf2dol || true)"
    if [[ -z "${ELF2DOL}" ]]; then
      for cand in "${DEVKITPRO}/tools/bin/elf2dol"; do
        if [[ -x "${cand}" ]]; then
          ELF2DOL="${cand}"
          break
        fi
      done
    fi
    test -n "${ELF2DOL}"
    rm -rf "${APPDIR}"
    mkdir -p "${APPDIR}" "${STAGE}/apps/bennugd64"
    cp /src/ports/shared/assets/demos/*.dcb "${APPDIR}/"
    cp /src/ports/shared/assets/demos/hello.dcb "${APPDIR}/main.dcb"
    cp /src/ports/wii/assets/key2joy.cfg "${APPDIR}/key2joy.cfg"
    sed "s|<version>dev</version>|<version>${BENNUGD_VERSION}</version>|" \
      /src/ports/wii/assets/meta.xml > "${APPDIR}/meta.xml"
    DOL="${APPDIR}/boot.dol"
    "${ELF2DOL}" "${ELF}" "${DOL}"
    python3 /src/ports/wii/scripts/pad-wii-dol.py "${DOL}"
    cmake --install "${WII_BUILD}" --prefix "${STAGE}"
    # Debug sections sit at vaddr 0; strip so File→Open of the ELF cannot
    # map them over page 0 in Dolphin.
    if command -v powerpc-eabi-strip >/dev/null; then
      powerpc-eabi-strip -g "${ELF}" || true
    fi
    cp "${ELF}" "${STAGE}/bgdi.elf"
    cp "${APPDIR}/"* "${STAGE}/apps/bennugd64/"
    test -s "${STAGE}/apps/bennugd64/boot.dol"
    test -s "${STAGE}/apps/bennugd64/main.dcb"
    test -s "${STAGE}/bgdi.elf"
  '
