# shellcheck shell=bash
# Sourced by scripts/build.sh.

case "${SECOND}" in
  static|shared) ;;
  *) echo "${USAGE}" >&2; exit 1 ;;
esac

PACKAGE_PRESET="${SECOND}"
PACKAGE_CMAKE_ARGS=("-DSTAGE=/src/dist/linux-${SECOND}" -DRUN_TESTS=ON)
if [[ "${PLATFORM}" == "windows" ]]; then
  PACKAGE_PRESET="windows-${SECOND}"
  PACKAGE_CMAKE_ARGS=("-DSTAGE=/src/dist/windows-x86_64-${SECOND}")
fi
PACKAGE_RUNNER=(cmake)
source "${ROOT}/ports/shared/scripts/cmake-package.sh"
