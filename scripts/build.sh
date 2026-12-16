#!/usr/bin/env bash
# Dispatch a build to its platform recipe.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "${ROOT}"

USAGE="usage: $0 <port> [architecture|device|simulator] [static|shared|libretro|image|shell]
       See BUILDING.md for available ports and commands."

if [[ -f "${ROOT}/versions.env" ]]; then
  set -a
  # shellcheck disable=SC1091
  source "${ROOT}/versions.env"
  set +a
fi

PLATFORM="${1:-linux}"
SECOND="${2:-}"
if [[ "${PLATFORM}" == *-* && -z "${SECOND}" ]]; then
  SECOND="${PLATFORM#*-}"
  PLATFORM="${PLATFORM%%-*}"
fi
SECOND="${SECOND:-static}"
PORT_DIR="${ROOT}/ports/${PLATFORM}"
if [[ ! -f "${PORT_DIR}/Dockerfile" ]]; then
  echo "${USAGE}" >&2
  exit 1
fi

IS_LIBRETRO=0
if [[ "${SECOND}" == "libretro" || "${3:-}" == "libretro" || "${4:-}" == "libretro" ]]; then
  IS_LIBRETRO=1
fi

source "${ROOT}/ports/shared/scripts/docker-config.sh"
if [[ "${SECOND}" == "image-config" ]]; then
  printf '%s\n' "context=ports" "file=ports/${PLATFORM}/Dockerfile" \
    "tag=${IMAGE}" "target=${DOCKER_TARGET}" "platform=${DOCKER_PLATFORM:-linux/amd64}"
  printf '%s\n' 'args<<BUILD_ARGS'
  for arg in ${DOCKER_BUILD_ARGS[@]+"${DOCKER_BUILD_ARGS[@]}"}; do
    printf '%s\n' "${arg}"
  done
  printf '%s\n' 'BUILD_ARGS'
  exit 0
fi

if [[ "${IS_LIBRETRO}" == "1" || "${SECOND}" == "libretro-config" ]]; then
  source "${ROOT}/ports/libretro/scripts/configure.sh" "${SECOND}" "${3:-}" "${4:-}"
fi
if [[ "${SECOND}" == "libretro-config" ]]; then
  printf '%s\n' "${PRESET}" "${BUILD_DIR#/src/}" "${STAGE#/src/}"
  exit 0
fi

NATIVE_APPLE_SIM=0
if [[ "${PLATFORM}" == "tvos" || "${PLATFORM}" == "ios" ]] &&
   [[ "${SECOND}" == "simulator" && "${IS_LIBRETRO}" == "0" && "$(uname -s)" == "Darwin" ]]; then
  NATIVE_APPLE_SIM=1
fi

if [[ "${NATIVE_APPLE_SIM}" != "1" ]] && ! command -v docker >/dev/null 2>&1; then
  echo "Docker is required (https://docs.docker.com/get-docker/)." >&2
  exit 1
fi

DOCKER_RUN=(docker run --rm -v "${ROOT}:/src" -w /src -e HOME=/tmp)
if [[ -n "${DOCKER_PLATFORM}" ]]; then
  DOCKER_RUN+=(--platform "${DOCKER_PLATFORM}")
fi

if [[ "${SECOND}" == "image" ]] ||
   [[ "${SKIP_DOCKER_BUILD:-}" != "1" && "${NATIVE_APPLE_SIM}" != "1" ]]; then
  DOCKER_BUILD=(docker build)
  if [[ -n "${DOCKER_TARGET}" ]]; then
    DOCKER_BUILD+=(--target "${DOCKER_TARGET}")
  fi
  for arg in ${DOCKER_BUILD_ARGS[@]+"${DOCKER_BUILD_ARGS[@]}"}; do
    DOCKER_BUILD+=(--build-arg "${arg}")
  done
  if [[ -n "${DOCKER_PLATFORM}" ]]; then
    DOCKER_BUILD+=(--platform "${DOCKER_PLATFORM}")
  fi
  "${DOCKER_BUILD[@]}" \
    -t "${IMAGE}" -f "${PORT_DIR}/Dockerfile" "${ROOT}/ports"
fi
if [[ "${SECOND}" == "image" ]]; then
  exit 0
fi
if [[ "${SECOND}" == "shell" ]]; then
  exec "${DOCKER_RUN[@]}" -it "${IMAGE}" bash
fi

if [[ -z "${BENNUGD_VERSION:-}" ]]; then
  BENNUGD_VERSION="$(git describe --tags --exact-match HEAD 2>/dev/null \
    || git describe --tags --always --dirty 2>/dev/null \
    || echo dev)"
fi
export BENNUGD_VERSION

if [[ "${IS_LIBRETRO}" == "1" ]]; then
  source "${ROOT}/ports/libretro/scripts/build.sh"
  exit
fi

case "${PLATFORM}" in
  ios|tvos) source "${ROOT}/ports/shared/scripts/build-apple-mobile.sh" ;;
  linux|windows) source "${ROOT}/ports/shared/scripts/build-desktop.sh" ;;
  *)
    if [[ -f "${PORT_DIR}/scripts/build.sh" ]]; then
      source "${ROOT}/ports/shared/scripts/fetch-content.sh"
      source "${PORT_DIR}/scripts/build.sh"
    fi
    ;;
esac
source "${ROOT}/ports/shared/scripts/cmake-package.sh"
