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
  exec cmake "-DPLATFORM=${PLATFORM}" -P "${DOCKER_CONFIG}"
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

PACKAGE_RUNNER=()
PACKAGE_CMAKE_ARGS=()
PACKAGE_DOCKER_ARGS=()

prepare_docker_command() {
  local mode="$1" args arg
  shift
  args="$(cmake "-DPLATFORM=${PLATFORM}" "-DMODE=${mode}" "-DAPPLE_VARIANT=${APPLE_VARIANT:-device}" \
    "-DPRESET=${PACKAGE_PRESET:-}" "-DBUILD_DIR=${PACKAGE_BUILD_DIR:-}" "-DINSTALL_DIR=${PACKAGE_INSTALL_DIR:-}" \
    "-DLIBRETRO=${IS_LIBRETRO:-0}" "-DRUNNER_COUNT=${#PACKAGE_RUNNER[@]}" "-DCMAKE_ARG_COUNT=${#PACKAGE_CMAKE_ARGS[@]}" \
    -P "${ROOT}/ports/shared/cmake/DockerCommand.cmake" -- "$@")"

  # CMake's env command preserves the terminal streams and Docker's exit code.
  DOCKER_COMMAND=(cmake -E env)
  while IFS= read -r arg; do
    if [[ -n "${arg}" ]]; then
      printf -v arg '%b' "${arg}"
    fi
    DOCKER_COMMAND+=("${arg}")
  done <<< "${args}"
}

if [[ "${NATIVE_APPLE_SIM}" != "1" ]]; then
  if ! command -v docker >/dev/null 2>&1; then
    echo "Docker is required (https://docs.docker.com/get-docker/)." >&2
    exit 1
  fi
  if [[ "${SECOND}" == "image" ]]; then
    prepare_docker_command image
    exec "${DOCKER_COMMAND[@]}"
  fi
  if [[ "${SKIP_DOCKER_BUILD:-}" != "1" ]]; then
    prepare_docker_command image
    "${DOCKER_COMMAND[@]}"
  fi
  if [[ "${SECOND}" == "shell" ]]; then
    prepare_docker_command shell
    exec "${DOCKER_COMMAND[@]}"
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
prepare_docker_command package \
  ${PACKAGE_RUNNER[@]+"${PACKAGE_RUNNER[@]}"} \
  ${PACKAGE_CMAKE_ARGS[@]+"${PACKAGE_CMAKE_ARGS[@]}"} \
  ${PACKAGE_DOCKER_ARGS[@]+"${PACKAGE_DOCKER_ARGS[@]}"}
exec "${DOCKER_COMMAND[@]}"
