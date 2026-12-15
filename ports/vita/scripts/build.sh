# shellcheck shell=bash
# Sourced by scripts/build.sh.

echo "image: ${IMAGE}"
echo "preset: vita-host + vita-arm"
echo "version: ${BENNUGD_VERSION}"
scrub_fetchcontent "${ROOT}/build-vita-host/_deps"
scrub_fetchcontent "${ROOT}/build-vita-arm/_deps"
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
  "${IMAGE}" \
  bash -c 'set -euo pipefail
    unset CC CXX CFLAGS CXXFLAGS
    test -n "${VITASDK:-}"
    test -x "${VITASDK}/bin/arm-vita-eabi-gcc"
    test -x "${VITASDK}/bin/vita-elf-create"
    test -x "${VITASDK}/bin/vita-make-fself"
    test -x "${VITASDK}/bin/vita-pack-vpk"
    test -x "${VITASDK}/bin/vita-mksfoex"
    HOST_BUILD=/src/build-vita-host
    VITA_BUILD=/src/build-vita-arm
    GAMEDIR=/src/build-vita-game
    STAGE=/src/dist/vita-arm-static
    FETCH_DIR="${HOST_BUILD}/_deps"
    COMMON=(
      -DBENNUGD_VERSION="${BENNUGD_VERSION}"
      -DBENNUGD_ZLIB_VERSION="${ZLIB_VERSION}"
      -DBENNUGD_LIBPNG_VERSION="${LIBPNG_VERSION}"
      -DBENNUGD_SDL3_REF="${SDL3_REF}"
      -DBENNUGD_SDL3_MIXER_REF="${SDL3_MIXER_REF}"
    )
    cmake --preset vita-host "${COMMON[@]}"
    cmake --build --preset vita-host
    /src/ports/shared/scripts/compile-web-demos.sh "${HOST_BUILD}/core/bgdc/src/bgdc"
    cmake --preset vita-arm \
      "${COMMON[@]}" \
      -DFETCHCONTENT_SOURCE_DIR_ZLIB="${FETCH_DIR}/zlib-src"
    cmake --build --preset vita-arm
    ELF=""
    for cand in \
      "${VITA_BUILD}/core/bgdi/src/bgdi" \
      "${VITA_BUILD}/core/bgdi/src/bgdi.elf"
    do
      if [[ -f "${cand}" ]]; then
        ELF="${cand}"
        break
      fi
    done
    if [[ -z "${ELF}" ]]; then
      ELF="$(find "${VITA_BUILD}/core/bgdi" \( -type f -o -type l \) \( -name bgdi -o -name bgdi.elf \) | grep -v /CMakeFiles/ | head -n 1 || true)"
    fi
    test -n "${ELF}"
    test -s "${ELF}"
    rm -rf "${GAMEDIR}"
    mkdir -p "${GAMEDIR}" "${STAGE}"
    cp "${ELF}" "${GAMEDIR}/bgdi.elf"
    "${VITASDK}/bin/vita-elf-create" "${GAMEDIR}/bgdi.elf" "${GAMEDIR}/bgdi.velf"
    "${VITASDK}/bin/vita-make-fself" -u "${GAMEDIR}/bgdi.velf" "${GAMEDIR}/eboot.bin"
    "${VITASDK}/bin/vita-mksfoex" -s TITLE_ID=BGDV00001 \
      -d PARENTAL_LEVEL=1 -d ATTRIBUTE2=12 \
      "BennuGD64" "${GAMEDIR}/param.sfo"
    cp /src/ports/shared/assets/demos/*.dcb "${GAMEDIR}/"
    cp /src/ports/shared/assets/demos/hello.dcb "${GAMEDIR}/main.dcb"
    cp /src/ports/vita/assets/key2joy.cfg "${GAMEDIR}/key2joy.cfg"
    (
      cd "${GAMEDIR}"
      "${VITASDK}/bin/vita-pack-vpk" -s param.sfo -b eboot.bin \
        -a main.dcb=main.dcb \
        -a key2joy.cfg=key2joy.cfg \
        "${STAGE}/bennugd64.vpk"
    )
    cmake --install "${VITA_BUILD}" --prefix "${STAGE}"
    cp "${GAMEDIR}/bgdi.elf" "${GAMEDIR}/eboot.bin" "${GAMEDIR}/main.dcb" "${STAGE}/"
    test -s "${STAGE}/bennugd64.vpk"
    test -s "${STAGE}/eboot.bin"
  '
