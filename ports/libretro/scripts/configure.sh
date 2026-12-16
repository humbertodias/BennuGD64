# shellcheck shell=bash

LIBRETRO_ARCH=""
LIBRETRO_SIM=0
for arg in "$@"; do
  [[ -z "${arg}" || "${arg}" == "libretro" || "${arg}" == "libretro-config" ]] && continue
  case "${arg}" in
    arm64|aarch64) LIBRETRO_ARCH="arm64" ;;
    x86_64|amd64) LIBRETRO_ARCH="x86_64" ;;
    simulator) LIBRETRO_SIM=1 ;;
    device|static|shared) ;;
    *)
      echo "${USAGE}" >&2
      exit 1
      ;;
  esac
done
if [[ ! -f "${PORT_DIR}/scripts/libretro.sh" ]]; then
  echo "Libretro is unavailable for ${PLATFORM}." >&2
  exit 1
fi

LIBRETRO_BUILD=""
LIBRETRO_DIST=""
LIBRETRO_SDK_ENV=""
LIBRETRO_SDK_NAME=""
source "${PORT_DIR}/scripts/libretro.sh"
BUILD_DIR="/src/build-${LIBRETRO_BUILD:-${PRESET}}"
STAGE="/src/dist/${LIBRETRO_DIST:-${PRESET}}"
