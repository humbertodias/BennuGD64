# shellcheck shell=bash
# Sourced by scripts/build.sh.

echo "image: ${IMAGE}"
echo "preset: ps3-host + ps3-ppu"
echo "version: ${BENNUGD_VERSION}"
scrub_fetchcontent "${ROOT}/build-ps3-host/_deps"
scrub_fetchcontent "${ROOT}/build-ps3-ppu/_deps"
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
  -e SDL3_PS3_REF="${SDL3_PS3_REF:-ps3}" \
  -e SDL3_MIXER_REF="${SDL3_MIXER_REF:-release-3.2.4}" \
  "${IMAGE}" \
  bash -c 'set -euo pipefail
    unset CC CXX CFLAGS CXXFLAGS
    test -n "${PS3DEV:-}"
    test -x "${PS3DEV}/ppu/bin/powerpc64-ps3-elf-gcc" \
      -o -x "${PS3DEV}/ppu/bin/ppu-gcc"
    HOST_BUILD=/src/build-ps3-host
    PS3_BUILD=/src/build-ps3-ppu
    PKGDIR=/src/build-ps3-pkg
    STAGE=/src/dist/ps3-ppu-static
    FETCH_DIR="${HOST_BUILD}/_deps"
    GAME_TITLE=BennuGD64
    GAME_ID=BGD300001
    CONTENT_ID=UP0000-BGD300001_00-0000000000000000
    APPVERSION=01.00
    COMMON=(
      -DBENNUGD_VERSION="${BENNUGD_VERSION}"
      -DBENNUGD_ZLIB_VERSION="${ZLIB_VERSION}"
      -DBENNUGD_LIBPNG_VERSION="${LIBPNG_VERSION}"
      -DBENNUGD_SDL3_REF="${SDL3_REF}"
      -DBENNUGD_SDL3_PS3_REF="${SDL3_PS3_REF}"
      -DBENNUGD_SDL3_MIXER_REF="${SDL3_MIXER_REF}"
    )
    cmake --preset ps3-host "${COMMON[@]}"
    cmake --build --preset ps3-host
    /src/ports/shared/scripts/compile-web-demos.sh "${HOST_BUILD}/core/bgdc/src/bgdc"
    cmake --preset ps3-ppu \
      "${COMMON[@]}"
    cmake --build --preset ps3-ppu
    ELF=""
    for cand in \
      "${PS3_BUILD}/core/bgdi/src/bgdi.elf" \
      "${PS3_BUILD}/core/bgdi/src/bgdi"
    do
      if [[ -f "${cand}" ]]; then
        ELF="${cand}"
        break
      fi
    done
    if [[ -z "${ELF}" ]]; then
      ELF="$(find "${PS3_BUILD}/core/bgdi" \( -type f -o -type l \) \( -name bgdi.elf -o -name bgdi \) | grep -v /CMakeFiles/ | head -n 1 || true)"
    fi
    test -n "${ELF}"
    test -s "${ELF}"
    rm -rf "${PKGDIR}" "${STAGE}"
    mkdir -p "${PKGDIR}" "${STAGE}"
    cp "${ELF}" "${PKGDIR}/bgdi.elf"
    SPRXLINKER=""
    for cand in "${PS3DEV}/bin/sprxlinker" sprxlinker; do
      if command -v "${cand}" >/dev/null 2>&1 || [[ -x "${cand}" ]]; then
        SPRXLINKER="${cand}"
        break
      fi
    done
    test -n "${SPRXLINKER}"
    "${SPRXLINKER}" "${PKGDIR}/bgdi.elf"
    STRIP=""
    for cand in \
      "${PS3DEV}/ppu/bin/powerpc64-ps3-elf-strip" \
      "${PS3DEV}/bin/ppu-strip" \
      ppu-strip \
      powerpc64-ps3-elf-strip
    do
      if command -v "${cand}" >/dev/null 2>&1 || [[ -x "${cand}" ]]; then
        STRIP="${cand}"
        break
      fi
    done
    if [[ -n "${STRIP}" ]]; then
      "${STRIP}" --strip-debug "${PKGDIR}/bgdi.elf" -o "${PKGDIR}/bgdi.stripped.elf" \
        || "${STRIP}" "${PKGDIR}/bgdi.elf" -o "${PKGDIR}/bgdi.stripped.elf"
    else
      cp "${PKGDIR}/bgdi.elf" "${PKGDIR}/bgdi.stripped.elf"
    fi
    MAKE_SELF_NPDRM=""
    for cand in "${PS3DEV}/bin/make_self_npdrm" make_self_npdrm; do
      if command -v "${cand}" >/dev/null 2>&1 || [[ -x "${cand}" ]]; then
        MAKE_SELF_NPDRM="${cand}"
        break
      fi
    done
    test -n "${MAKE_SELF_NPDRM}"
    mkdir -p "${PKGDIR}/pkg/USRDIR"
    "${MAKE_SELF_NPDRM}" "${PKGDIR}/bgdi.stripped.elf" "${PKGDIR}/pkg/USRDIR/EBOOT.BIN" "${CONTENT_ID}"
    cp /src/ports/shared/assets/demos/*.dcb "${PKGDIR}/pkg/USRDIR/"
    cp /src/ports/shared/assets/demos/hello.dcb "${PKGDIR}/pkg/USRDIR/main.dcb"
    cp /src/ports/ps3/assets/key2joy.cfg "${PKGDIR}/pkg/USRDIR/key2joy.cfg"
    SFOXML=""
    for cand in /src/ports/ps3/assets/sfo.xml "${PS3DEV}/bin/sfo.xml"; do
      if [[ -f "${cand}" ]]; then
        SFOXML="${cand}"
        break
      fi
    done
    test -n "${SFOXML}"
    cp "${SFOXML}" "${PKGDIR}/sfo.xml"
    sed -i "s/01\\.00/${APPVERSION}/g" "${PKGDIR}/sfo.xml"
    SFO=""
    for cand in "${PS3DEV}/bin/sfo" "${PS3DEV}/bin/sfo.py" sfo sfo.py; do
      if command -v "${cand}" >/dev/null 2>&1 || [[ -x "${cand}" ]]; then
        SFO="${cand}"
        break
      fi
    done
    test -n "${SFO}"
    if [[ "${SFO}" == *.py ]]; then
      python3 "${SFO}" --title "${GAME_TITLE}" --appid "${GAME_ID}" -f "${PKGDIR}/sfo.xml" "${PKGDIR}/pkg/PARAM.SFO"
    else
      "${SFO}" --title "${GAME_TITLE}" --appid "${GAME_ID}" -f "${PKGDIR}/sfo.xml" "${PKGDIR}/pkg/PARAM.SFO"
    fi
    if [[ -f "${PS3DEV}/bin/ICON0.PNG" ]]; then
      cp "${PS3DEV}/bin/ICON0.PNG" "${PKGDIR}/pkg/ICON0.PNG"
    fi
    PKGTOOL=""
    for cand in "${PS3DEV}/bin/pkg" "${PS3DEV}/bin/pkg.py" pkg.py; do
      if command -v "${cand}" >/dev/null 2>&1 || [[ -x "${cand}" ]]; then
        PKGTOOL="${cand}"
        break
      fi
    done
    test -n "${PKGTOOL}"
    if [[ "${PKGTOOL}" == *.py ]]; then
      python3 "${PKGTOOL}" --contentid "${CONTENT_ID}" "${PKGDIR}/pkg/" "${STAGE}/bennugd64.pkg"
    else
      "${PKGTOOL}" --contentid "${CONTENT_ID}" "${PKGDIR}/pkg/" "${STAGE}/bennugd64.pkg"
    fi
    cmake --install "${PS3_BUILD}" --prefix "${STAGE}"
    cp "${PKGDIR}/bgdi.elf" "${PKGDIR}/pkg/USRDIR/EBOOT.BIN" "${PKGDIR}/pkg/USRDIR/main.dcb" "${STAGE}/"
    test -s "${STAGE}/bennugd64.pkg"
    test -s "${STAGE}/EBOOT.BIN"
    test -s "${STAGE}/bgdi.elf"
  '
