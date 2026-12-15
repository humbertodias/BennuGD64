# shellcheck shell=bash
# Sourced by scripts/build.sh.

echo "image: ${IMAGE}"
echo "preset: psp-host + psp-mips"
echo "version: ${BENNUGD_VERSION}"
scrub_fetchcontent "${ROOT}/build-psp-host/_deps"
scrub_fetchcontent "${ROOT}/build-psp-mips/_deps"
"${DOCKER_RUN[@]}" --rm \
  -u "$(id -u):$(id -g)" \
  -v "${ROOT}:/src" \
  -w /src \
  -e HOME=/tmp \
  -e BENNUGD_VERSION="${BENNUGD_VERSION}" \
  -e BUILD_TYPE="${BUILD_TYPE:-Release}" \
  -e ZLIB_VERSION="${ZLIB_VERSION:-1.3.1}" \
  -e LIBPNG_VERSION="${LIBPNG_VERSION:-1.6.47}" \
  "${IMAGE}" \
  bash -c 'set -euo pipefail
    unset CC CXX CFLAGS CXXFLAGS
    test -n "${PSPDEV:-}"
    test -x "${PSPDEV}/bin/psp-gcc"
    test -x "${PSPDEV}/bin/pack-pbp"
    HOST_BUILD=/src/build-psp-host
    PSP_BUILD=/src/build-psp-mips
    GAMEDIR=/src/build-psp-game
    STAGE=/src/dist/psp-mips-static
    FETCH_DIR="${HOST_BUILD}/_deps"
    COMMON=(
      -DBENNUGD_VERSION="${BENNUGD_VERSION}"
      -DBENNUGD_ZLIB_VERSION="${ZLIB_VERSION}"
      -DBENNUGD_LIBPNG_VERSION="${LIBPNG_VERSION}"
    )
    cmake --preset psp-host "${COMMON[@]}"
    cmake --build --preset psp-host
    /src/ports/shared/scripts/compile-web-demos.sh "${HOST_BUILD}/core/bgdc/src/bgdc"
    cmake --preset psp-mips \
      "${COMMON[@]}" \
      -DFETCHCONTENT_SOURCE_DIR_ZLIB="${FETCH_DIR}/zlib-src"
    cmake --build --preset psp-mips
    ELF=""
    for cand in \
      "${PSP_BUILD}/core/bgdi/src/bgdi.elf" \
      "${PSP_BUILD}/core/bgdi/src/bgdi"
    do
      if [[ -f "${cand}" ]]; then
        ELF="${cand}"
        break
      fi
    done
    if [[ -z "${ELF}" ]]; then
      ELF="$(find "${PSP_BUILD}/core/bgdi" \( -type f -o -type l \) \( -name bgdi.elf -o -name bgdi \) | grep -v /CMakeFiles/ | head -n 1 || true)"
    fi
    test -n "${ELF}"
    test -s "${ELF}"
    rm -rf "${GAMEDIR}"
    mkdir -p "${GAMEDIR}" "${STAGE}"
    cp "${ELF}" "${GAMEDIR}/bgdi.elf"
    "${PSPDEV}/bin/psp-fixup-imports" "${GAMEDIR}/bgdi.elf"
    "${PSPDEV}/bin/mksfoex" -d MEMSIZE=1 -s "APP_VER=1.0" "BennuGD64" "${GAMEDIR}/PARAM.SFO"
    "${PSPDEV}/bin/pack-pbp" "${GAMEDIR}/EBOOT.PBP" "${GAMEDIR}/PARAM.SFO" \
      NULL NULL NULL NULL NULL "${GAMEDIR}/bgdi.elf" NULL
    cp /src/ports/shared/assets/demos/*.dcb "${GAMEDIR}/"
    cp /src/ports/shared/assets/demos/hello.dcb "${GAMEDIR}/main.dcb"
    cmake --install "${PSP_BUILD}" --prefix "${STAGE}"
    cp "${GAMEDIR}/EBOOT.PBP" "${GAMEDIR}/bgdi.elf" "${STAGE}/"
    cp "${GAMEDIR}/"* "${STAGE}/" 2>/dev/null || true
    test -s "${STAGE}/EBOOT.PBP"
    test -s "${STAGE}/bgdi.elf"
  '
