#!/usr/bin/env bash
# Dispatch a build to its platform recipe.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "${ROOT}"

USAGE="usage: $0 [--build-config] <port> [architecture|device|simulator] [static|shared|libretro|image|shell]
       See BUILDING.md for available ports and commands."

if [[ -f "${ROOT}/versions.env" ]]; then
  set -a
  # shellcheck disable=SC1091
  source "${ROOT}/versions.env"
  set +a
fi

BUILD_CONFIG_ONLY=0
if [[ "${1:-}" == "--build-config" ]]; then
  BUILD_CONFIG_ONLY=1
  shift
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

if [[ "${SECOND}" == "libretro-config" ]]; then
  BUILD_CONFIG_ONLY=1
fi
if [[ "${BUILD_CONFIG_ONLY}" == 1 ]]; then
  case "${SECOND}" in
    image|image-config|shell) echo "${USAGE}" >&2; exit 1 ;;
  esac
fi

DOCKER_CONFIG="${ROOT}/ports/shared/cmake/DockerConfig.cmake"
if [[ "${SECOND}" == "image-config" ]]; then
  exec cmake "-DPLATFORM=${PLATFORM}" -DIMAGE_CONFIG=ON -P "${DOCKER_CONFIG}"
fi

NATIVE_APPLE_SIM=0
if [[ "${SECOND}" != image && "${SECOND}" != shell ]]; then
  config="$(cmake "-DPLATFORM=${PLATFORM}" "-DARG2=${SECOND}" "-DARG3=${3:-}" "-DARG4=${4:-}" \
    -P "${ROOT}/ports/shared/cmake/BuildConfig.cmake")"
  {
    IFS= read -r PACKAGE_PRESET
    IFS= read -r PACKAGE_BUILD_DIR
    IFS= read -r PACKAGE_INSTALL_DIR
    IFS= read -r IS_LIBRETRO
    IFS= read -r APPLE_VARIANT
    IFS= read -r NATIVE_APPLE_SIM
  } <<< "${config}"
  if [[ "${BUILD_CONFIG_ONLY}" == 1 ]]; then
    printf '%s\n' "${PACKAGE_PRESET}" "${PACKAGE_BUILD_DIR}" "${PACKAGE_INSTALL_DIR}"
    exit 0
  fi
fi

if [[ "${NATIVE_APPLE_SIM}" != "1" ]]; then
  if ! command -v docker >/dev/null 2>&1; then
    echo "Docker is required (https://docs.docker.com/get-docker/)." >&2
    exit 1
  fi
  docker_config="$(cmake "-DPLATFORM=${PLATFORM}" "-DAPPLE_VARIANT=${APPLE_VARIANT:-device}" -P "${DOCKER_CONFIG}")"
  DOCKER_BUILD_ARGS=()
  DOCKER_CMAKE_ARGS=()
  DOCKER_CMAKE_RUNNER=()
  while IFS= read -r setting; do
    value="${setting#*=}"
    # Bash 3.2 can retain the previous value when decoding an empty field.
    if [[ -n "${value}" ]]; then
      printf -v value '%b' "${value}"
    fi
    case "${setting%%=*}" in
      image) IMAGE="${value}" ;;
      platform) DOCKER_PLATFORM="${value}" ;;
      target) DOCKER_TARGET="${value}" ;;
      sdk-env) SDK_ENV="${value}" ;;
      sdk-path) SDK_PATH="${value}" ;;
      build-arg) DOCKER_BUILD_ARGS+=("${value}") ;;
      cmake-arg) DOCKER_CMAKE_ARGS+=("${value}") ;;
      runner) DOCKER_CMAKE_RUNNER+=("${value}") ;;
    esac
  done <<< "${docker_config}"

  DOCKER_RUN=(docker run --rm -v "${ROOT}:/src" -w /src -e HOME=/tmp)
  if [[ -n "${DOCKER_PLATFORM}" ]]; then
    DOCKER_RUN+=(--platform "${DOCKER_PLATFORM}")
  fi
  if [[ "${SECOND}" == "image" || "${SKIP_DOCKER_BUILD:-}" != "1" ]]; then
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
fi

if [[ -z "${BENNUGD_VERSION:-}" ]]; then
  BENNUGD_VERSION="$(git describe --tags --exact-match HEAD 2>/dev/null \
    || git describe --tags --always --dirty 2>/dev/null \
    || echo dev)"
fi
export BENNUGD_VERSION

if [[ "${NATIVE_APPLE_SIM}" == 1 ]]; then
  exec cmake "-DPRESET=${PACKAGE_PRESET}" "-DBUILD_DIR=${PACKAGE_BUILD_DIR}" \
    "-DSTAGE=${ROOT}/${PACKAGE_INSTALL_DIR}" -DBUILD_CONFIG=Debug -P "${ROOT}/ports/shared/cmake/BuildPreset.cmake"
fi
if [[ "${IS_LIBRETRO}" == "0" && -f "${PORT_DIR}/scripts/build.sh" ]]; then
  source "${ROOT}/ports/shared/scripts/fetch-content.sh"
  source "${PORT_DIR}/scripts/build.sh"
fi
source "${ROOT}/ports/shared/scripts/cmake-package.sh"
