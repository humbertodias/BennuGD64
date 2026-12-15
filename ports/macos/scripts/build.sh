# shellcheck shell=bash
# Sourced by scripts/build.sh.

MACOS_ARCH="${MACOS_ARCH:-x86_64}"
LINKAGE="static"
for arg in "${SECOND}" "${3:-}"; do
  [[ -z "${arg}" ]] && continue
  case "${arg}" in
    static|shared|libretro) LINKAGE="${arg}" ;;
    arm64|aarch64) MACOS_ARCH="arm64" ;;
    x86_64|amd64) MACOS_ARCH="x86_64" ;;
    *)
      echo "${USAGE}" >&2
      exit 1
      ;;
  esac
done
PRESET="macos-${MACOS_ARCH}-${LINKAGE}"
BUILD_DIR="/src/build-macos-${MACOS_ARCH}-${LINKAGE}"
STAGE="/src/dist/macos-${MACOS_ARCH}-${LINKAGE}"
echo "image: ${IMAGE}"
echo "preset: ${PRESET}"
echo "version: ${BENNUGD_VERSION}"
# Failed configure leaves Darwin binutils unset in the cache.
rm -f "${ROOT}/${BUILD_DIR#/src/}/CMakeCache.txt"
rm -rf "${ROOT}/${BUILD_DIR#/src/}/CMakeFiles"
scrub_fetchcontent "${ROOT}/${BUILD_DIR#/src/}/_deps"
docker run --rm \
  -u "$(id -u):$(id -g)" \
  -v "${ROOT}:/src" \
  -w /src \
  -e HOME=/tmp \
  -e BENNUGD_VERSION="${BENNUGD_VERSION}" \
  -e ZLIB_VERSION="${ZLIB_VERSION:-1.3.1}" \
  -e LIBPNG_VERSION="${LIBPNG_VERSION:-1.6.47}" \
  -e SDL3_REF="${SDL3_REF:-release-3.4.14}" \
  -e SDL3_MIXER_REF="${SDL3_MIXER_REF:-release-3.2.4}" \
  -e PRESET="${PRESET}" \
  -e BUILD_DIR="${BUILD_DIR}" \
  -e STAGE="${STAGE}" \
  "${IMAGE}" \
  bash -c 'set -euo pipefail
    if command -v osxcross-conf >/dev/null; then
      eval "$(osxcross-conf)"
    fi
    cmake --preset "${PRESET}" \
      -DBENNUGD_VERSION="${BENNUGD_VERSION}" \
      -DBENNUGD_ZLIB_VERSION="${ZLIB_VERSION}" \
      -DBENNUGD_LIBPNG_VERSION="${LIBPNG_VERSION}" \
      -DBENNUGD_SDL3_REF="${SDL3_REF}" \
      -DBENNUGD_SDL3_MIXER_REF="${SDL3_MIXER_REF}"
    cmake --build --preset "${PRESET}"
    cmake --install "${BUILD_DIR}" --prefix "${STAGE}"
    bash /src/ports/macos/scripts/codesign.sh "${STAGE}"
  '
