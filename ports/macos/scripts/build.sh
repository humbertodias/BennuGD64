# shellcheck shell=bash
# Sourced by scripts/build.sh.

MACOS_ARCH="${MACOS_ARCH:-x86_64}"
LINKAGE=static
for arg in "${SECOND}" "${3:-}"; do
  case "${arg}" in
    static|shared) LINKAGE="${arg}" ;;
    arm64|aarch64) MACOS_ARCH=arm64 ;;
    x86_64|amd64) MACOS_ARCH=x86_64 ;;
    "") ;;
    *) echo "${USAGE}" >&2; exit 1 ;;
  esac
done
PACKAGE_PRESET="macos-${MACOS_ARCH}-${LINKAGE}"
PACKAGE_RUNNER=(bash -c 'set -e; if command -v osxcross-conf >/dev/null; then eval "$(osxcross-conf)"; fi; exec cmake "$@"' bash)
PACKAGE_CMAKE_ARGS=("-DSTAGE=/src/dist/${PACKAGE_PRESET}" -DCODESIGN=ON)
source "${ROOT}/ports/shared/scripts/cmake-package.sh"
