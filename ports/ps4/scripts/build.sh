# shellcheck shell=bash
# Sourced by scripts/build.sh.

echo "image: ${IMAGE}"
echo "preset: ps4-host + ps4-x86_64"
echo "version: ${BENNUGD_VERSION}"
scrub_fetchcontent "${ROOT}/build-ps4-host/_deps"
scrub_fetchcontent "${ROOT}/build-ps4-x86_64/_deps"
"${DOCKER_RUN[@]}" --rm \
  -u "$(id -u):$(id -g)" \
  -v "${ROOT}:/src" \
  -w /src \
  -e HOME=/tmp \
  -e DOTNET_SYSTEM_GLOBALIZATION_INVARIANT=1 \
  -e BENNUGD_VERSION="${BENNUGD_VERSION}" \
  -e BUILD_TYPE="${BUILD_TYPE:-Release}" \
  -e ZLIB_VERSION="${ZLIB_VERSION:-1.3.1}" \
  -e LIBPNG_VERSION="${LIBPNG_VERSION:-1.6.47}" \
  -e SDL3_REF="${SDL3_REF:-release-3.4.14}" \
  -e SDL3_MIXER_REF="${SDL3_MIXER_REF:-release-3.2.4}" \
  "${IMAGE}" \
  bash -c 'set -euo pipefail
    unset CC CXX CFLAGS CXXFLAGS
    test -n "${OO_PS4_TOOLCHAIN:-}"
    test -f "${OO_PS4_TOOLCHAIN}/link.x"
    test -x "$(command -v clang)"
    test -x "$(command -v ld.lld)"
    HOST_BUILD=/src/build-ps4-host
    PS4_BUILD=/src/build-ps4-x86_64
    PKGDIR=/src/build-ps4-pkg
    STAGE=/src/dist/ps4-x86_64-static
    # Keep PS4 IDs in one place; console install rejects mismatched
    # CONTENT_IDs (SCE_BGFT_ERROR_INVALID_CONTENTID).
    # ports/ps4/assets/pkg.env is documented alongside the PKG metadata.
    source /src/ports/ps4/assets/pkg.env
    GAME_TITLE="${TITLE}"
    GAME_ID="${TITLE_ID}"
    APPVERSION="${VERSION}"
    OO_BIN=""
    for cand in "${OO_PS4_TOOLCHAIN}/bin/linux" "${OO_PS4_TOOLCHAIN}/bin"; do
      if [[ -d "${cand}" ]]; then OO_BIN="${cand}"; break; fi
    done
    test -n "${OO_BIN}"
    CREATE_FSELF=""
    for cand in "${OO_BIN}/create-fself" create-fself; do
      if command -v "${cand}" >/dev/null 2>&1 || [[ -x "${cand}" ]]; then
        CREATE_FSELF="${cand}"
        break
      fi
    done
    test -n "${CREATE_FSELF}"
    PKGTOOL=""
    for cand in "${OO_BIN}/PkgTool.Core" PkgTool.Core; do
      if command -v "${cand}" >/dev/null 2>&1 || [[ -x "${cand}" ]]; then
        PKGTOOL="${cand}"
        break
      fi
    done
    test -n "${PKGTOOL}"
    CREATE_GP4=""
    for cand in "${OO_BIN}/create-gp4" create-gp4; do
      if command -v "${cand}" >/dev/null 2>&1 || [[ -x "${cand}" ]]; then
        CREATE_GP4="${cand}"
        break
      fi
    done
    test -n "${CREATE_GP4}"
    COMMON=(
      -DBENNUGD_VERSION="${BENNUGD_VERSION}"
      -DBENNUGD_ZLIB_VERSION="${ZLIB_VERSION}"
      -DBENNUGD_LIBPNG_VERSION="${LIBPNG_VERSION}"
      -DBENNUGD_SDL3_REF="${SDL3_REF}"
      -DBENNUGD_SDL3_MIXER_REF="${SDL3_MIXER_REF}"
    )
    cmake --preset ps4-host "${COMMON[@]}"
    cmake --build --preset ps4-host
    /src/ports/shared/scripts/compile-web-demos.sh "${HOST_BUILD}/core/bgdc/src/bgdc"
    cmake --preset ps4-x86_64 "${COMMON[@]}"
    cmake --build --preset ps4-x86_64
    ELF=""
    for cand in \
      "${PS4_BUILD}/core/bgdi/src/bgdi.elf" \
      "${PS4_BUILD}/core/bgdi/src/bgdi"
    do
      if [[ -f "${cand}" ]]; then
        ELF="${cand}"
        break
      fi
    done
    if [[ -z "${ELF}" ]]; then
      ELF="$(find "${PS4_BUILD}/core/bgdi" \( -type f -o -type l \) \( -name bgdi.elf -o -name bgdi \) | grep -v /CMakeFiles/ | head -n 1 || true)"
    fi
    test -n "${ELF}"
    test -s "${ELF}"
    rm -rf "${PKGDIR}" "${STAGE}"
    mkdir -p "${PKGDIR}/sce_sys/about" "${PKGDIR}/sce_module" "${STAGE}"
    cp "${ELF}" "${PKGDIR}/bgdi.elf"
    "${CREATE_FSELF}" -in="${PKGDIR}/bgdi.elf" -out="${PKGDIR}/bgdi.oelf" --eboot "${PKGDIR}/eboot.bin" --paid 0x3800000000000011
    test -s "${PKGDIR}/eboot.bin"
    cp /src/ports/shared/assets/demos/*.dcb "${PKGDIR}/"
    cp /src/ports/shared/assets/demos/hello.dcb "${PKGDIR}/main.dcb"
    cp /src/ports/ps4/assets/key2joy.cfg "${PKGDIR}/key2joy.cfg"
    for sample in \
      "${OO_PS4_TOOLCHAIN}/samples/hello_world" \
      "${OO_PS4_TOOLCHAIN}/samples/input"
    do
      if [[ -d "${sample}/sce_module" ]]; then
        cp -a "${sample}/sce_module/." "${PKGDIR}/sce_module/"
      fi
      if [[ -f "${sample}/sce_sys/about/right.sprx" ]]; then
        cp "${sample}/sce_sys/about/right.sprx" "${PKGDIR}/sce_sys/about/right.sprx"
      fi
    done
    for required_prx in libc.prx libSceFios2.prx; do
      if [[ ! -s "${PKGDIR}/sce_module/${required_prx}" ]]; then
        echo "PS4 packaging error: missing sce_module/${required_prx}" >&2
        exit 1
      fi
    done
    "${PKGTOOL}" sfo_new "${PKGDIR}/sce_sys/param.sfo"
    "${PKGTOOL}" sfo_setentry "${PKGDIR}/sce_sys/param.sfo" APP_TYPE --type Integer --maxsize 4 --value 1
    "${PKGTOOL}" sfo_setentry "${PKGDIR}/sce_sys/param.sfo" APP_VER --type Utf8 --maxsize 8 --value "${APPVERSION}"
    "${PKGTOOL}" sfo_setentry "${PKGDIR}/sce_sys/param.sfo" ATTRIBUTE --type Integer --maxsize 4 --value 0
    "${PKGTOOL}" sfo_setentry "${PKGDIR}/sce_sys/param.sfo" CATEGORY --type Utf8 --maxsize 4 --value gd
    "${PKGTOOL}" sfo_setentry "${PKGDIR}/sce_sys/param.sfo" CONTENT_ID --type Utf8 --maxsize 48 --value "${CONTENT_ID}"
    "${PKGTOOL}" sfo_setentry "${PKGDIR}/sce_sys/param.sfo" DOWNLOAD_DATA_SIZE --type Integer --maxsize 4 --value 0
    "${PKGTOOL}" sfo_setentry "${PKGDIR}/sce_sys/param.sfo" SYSTEM_VER --type Integer --maxsize 4 --value 0
    "${PKGTOOL}" sfo_setentry "${PKGDIR}/sce_sys/param.sfo" TITLE --type Utf8 --maxsize 128 --value "${GAME_TITLE}"
    "${PKGTOOL}" sfo_setentry "${PKGDIR}/sce_sys/param.sfo" TITLE_ID --type Utf8 --maxsize 12 --value "${GAME_ID}"
    "${PKGTOOL}" sfo_setentry "${PKGDIR}/sce_sys/param.sfo" VERSION --type Utf8 --maxsize 8 --value "${APPVERSION}"
    if [[ ! -f "${PKGDIR}/sce_sys/icon0.png" ]]; then
      python3 - <<'"'"'PY'"'"'
import struct, zlib, pathlib
path = pathlib.Path("/src/build-ps4-pkg/sce_sys/icon0.png")
path.parent.mkdir(parents=True, exist_ok=True)
def chunk(tag, data):
    return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xffffffff)
width = height = 512
rows = []
for y in range(height):
    row = bytearray([0])
    for x in range(width):
        band = 18 if ((x // 64) + (y // 64)) % 2 else 0
        row.extend((20 + band, 36 + band, 96 + band))
    rows.append(bytes(row))
raw = b"".join(rows)
png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b"")
path.write_bytes(png)
PY
    fi
    FILES=(eboot.bin sce_sys/param.sfo sce_sys/icon0.png main.dcb key2joy.cfg)
    if [[ -f "${PKGDIR}/sce_sys/about/right.sprx" ]]; then
      FILES+=(sce_sys/about/right.sprx)
    fi
    while IFS= read -r -d "" f; do
      FILES+=("${f#${PKGDIR}/}")
    done < <(find "${PKGDIR}/sce_module" -type f -print0 2>/dev/null || true)
    for dcb in "${PKGDIR}"/*.dcb; do
      base="$(basename "${dcb}")"
      if [[ "${base}" != "main.dcb" ]]; then
        FILES+=("${base}")
      fi
    done
    (
      cd "${PKGDIR}"
      "${CREATE_GP4}" -out pkg.gp4 --content-id="${CONTENT_ID}" --files "${FILES[*]}"
      "${PKGTOOL}" pkg_build pkg.gp4 .
    )
    PKG_OUT=""
    for cand in "${PKGDIR}/${CONTENT_ID}.pkg" "${PKGDIR}"/*.pkg; do
      if [[ -f "${cand}" ]]; then PKG_OUT="${cand}"; break; fi
    done
    test -n "${PKG_OUT}"
    cp "${PKG_OUT}" "${STAGE}/bennugd64.pkg"
    cmake --install "${PS4_BUILD}" --prefix "${STAGE}"
    cp "${PKGDIR}/bgdi.elf" "${PKGDIR}/eboot.bin" "${PKGDIR}/main.dcb" "${PKGDIR}/key2joy.cfg" "${STAGE}/"

    test -s "${STAGE}/bennugd64.pkg"
    test -s "${STAGE}/eboot.bin"
    test -s "${STAGE}/bgdi.elf"
  '
