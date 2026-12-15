# shellcheck shell=bash
# Sourced by scripts/build.sh.

echo "image: ${IMAGE}"
echo "preset: switch-host + switch-aarch64"
echo "version: ${BENNUGD_VERSION}"
scrub_fetchcontent "${ROOT}/build-switch-host/_deps"
scrub_fetchcontent "${ROOT}/build-switch-aarch64/_deps"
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
  -e SDL3_SWITCH_REF="${SDL3_SWITCH_REF:-switch-sdl-3.4}" \
  -e SDL3_MIXER_REF="${SDL3_MIXER_REF:-release-3.2.4}" \
  "${IMAGE}" \
  bash -c 'set -euo pipefail
    unset CC CXX CFLAGS CXXFLAGS
    test -n "${DEVKITPRO:-}"
    test -f "${DEVKITPRO}/libnx/switch.specs"
    HOST_BUILD=/src/build-switch-host
    NX_BUILD=/src/build-switch-aarch64
    ROMFS=/src/build-switch-romfs
    STAGE=/src/dist/switch-aarch64-static
    FETCH_DIR="${HOST_BUILD}/_deps"
    COMMON=(
      -DBENNUGD_VERSION="${BENNUGD_VERSION}"
      -DBENNUGD_ZLIB_VERSION="${ZLIB_VERSION}"
      -DBENNUGD_LIBPNG_VERSION="${LIBPNG_VERSION}"
      -DBENNUGD_SDL3_REF="${SDL3_REF}"
      -DBENNUGD_SDL3_SWITCH_REF="${SDL3_SWITCH_REF}"
      -DBENNUGD_SDL3_MIXER_REF="${SDL3_MIXER_REF}"
    )
    cmake --preset switch-host "${COMMON[@]}"
    cmake --build --preset switch-host
    /src/ports/shared/scripts/compile-web-demos.sh "${HOST_BUILD}/core/bgdc/src/bgdc"
    cmake --preset switch-aarch64 \
      "${COMMON[@]}" \
      -DFETCHCONTENT_SOURCE_DIR_ZLIB="${FETCH_DIR}/zlib-src"
    cmake --build --preset switch-aarch64
    ELF=""
    for cand in \
      "${NX_BUILD}/core/bgdi/src/bgdi.elf" \
      "${NX_BUILD}/core/bgdi/src/bgdi"
    do
      if [[ -f "${cand}" ]]; then
        ELF="${cand}"
        break
      fi
    done
    if [[ -z "${ELF}" ]]; then
      ELF="$(find "${NX_BUILD}/core/bgdi" \( -type f -o -type l \) \( -name bgdi.elf -o -name bgdi \) | grep -v /CMakeFiles/ | head -n 1 || true)"
    fi
    test -n "${ELF}"
    test -s "${ELF}"
    rm -rf "${ROMFS}"
    mkdir -p "${ROMFS}" "${STAGE}"
    cp /src/ports/shared/assets/demos/*.dcb "${ROMFS}/"
    cp /src/ports/shared/assets/demos/hello.dcb "${ROMFS}/main.dcb"
    cp /src/ports/switch/assets/key2joy.cfg "${ROMFS}/key2joy.cfg"
    NACP="${NX_BUILD}/bennugd64.nacp"
    NRO="${STAGE}/bennugd64.nro"
    nacptool --create "BennuGD64" "BennuGD64" "${BENNUGD_VERSION}" "${NACP}"
    ELF2NRO=(elf2nro "${ELF}" "${NRO}" --nacp="${NACP}" --romfsdir="${ROMFS}")
    if [[ -f "${DEVKITPRO}/libnx/default_icon.jpg" ]]; then
      ELF2NRO+=(--icon="${DEVKITPRO}/libnx/default_icon.jpg")
    fi
    "${ELF2NRO[@]}"
    cmake --install "${NX_BUILD}" --prefix "${STAGE}"
    cp "${ELF}" "${STAGE}/bgdi.elf"
    cp "${ROMFS}/key2joy.cfg" "${STAGE}/key2joy.cfg"
    cp /src/ports/switch/scripts/repack.py "${STAGE}/repack.py"
    test -s "${STAGE}/bennugd64.nro"
    test -s "${STAGE}/bgdi.elf"
    test -s "${STAGE}/key2joy.cfg"
    test -s "${STAGE}/repack.py"
  '
