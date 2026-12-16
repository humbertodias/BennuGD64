# shellcheck shell=bash
# Sourced by scripts/build.sh.

# GitHub archive tarball with retries (FetchContent's one-shot curl hits 429).
# Prefer a copy already fetched by another local/CI build of the same versions.
reuse_fetchcontent_src() {
  local dest="$1" name cand
  if [[ -f "${dest}/CMakeLists.txt" ]]; then
    return 0
  fi
  name="$(basename "${dest}")"
  for cand in \
    "${ROOT}/build-linux-static/_deps/${name}" \
    "${ROOT}/build-linux-shared/_deps/${name}" \
    "${ROOT}/build-windows-static/_deps/${name}" \
    "${ROOT}/build-windows-shared/_deps/${name}" \
    "${ROOT}/build-macos-x86_64-static/_deps/${name}" \
    "${ROOT}/build-macos-arm64-static/_deps/${name}" \
    "${ROOT}/build-android-arm64/_deps/${name}" \
    "${ROOT}/build-host/_deps/${name}" \
    "${ROOT}/build-psp-host/_deps/${name}" \
    "${ROOT}/build-vita-host/_deps/${name}" \
    "${ROOT}/build-tvos-host/_deps/${name}" \
    "${ROOT}/build-ios-host/_deps/${name}" \
    "${ROOT}/build-ps3-host/_deps/${name}" \
    "${ROOT}/build-ps4-host/_deps/${name}" \
    "${ROOT}/build-xbox-host/_deps/${name}" \
    "${ROOT}/build-xbox360-host/_deps/${name}" \
    "${ROOT}/build-pandora-host/_deps/${name}" \
    "${ROOT}/build-zeebo-host/_deps/${name}"
  do
    if [[ -f "${cand}/CMakeLists.txt" ]]; then
      echo "reuse: ${cand} -> ${dest}"
      rm -rf "${dest}"
      cp -a "${cand}" "${dest}"
      return 0
    fi
  done
  return 1
}

prefetch_github_archive() {
  local dest="$1" url="$2" tmp tarball top
  reuse_fetchcontent_src "${dest}" && return 0
  mkdir -p "$(dirname "${dest}")"
  tmp="$(mktemp -d "${TMPDIR:-/tmp}/bennugd-fetch.XXXXXX")"
  tarball="${tmp}/src.tgz"
  echo "prefetch: ${url}"
  curl -fsSL --retry 12 --retry-all-errors --retry-delay 5 -o "${tarball}" "${url}"
  tar -xzf "${tarball}" -C "${tmp}"
  top="$(find "${tmp}" -mindepth 1 -maxdepth 1 -type d | head -n 1)"
  rm -rf "${dest}"
  mv "${top}" "${dest}"
  rm -rf "${tmp}"
}

# Register the prefetched sources at their paths inside the Docker mount.
prefetch_package_sources() {
  local deps_dir="build-${PACKAGE_PRESET:-${PLATFORM}-package}/_deps"
  local dependency name repo ref source_dir options=""
  for dependency in "$@"; do
    case "${dependency}" in
      SDL3) name=sdl3; repo=libsdl-org/SDL; ref="${SDL3_REF}" ;;
      SDL3_MIXER) name=sdl3_mixer; repo=libsdl-org/SDL_mixer; ref="${SDL3_MIXER_REF}" ;;
      LIBPNG) name=libpng; repo=pnggroup/libpng; ref="v${LIBPNG_VERSION}" ;;
      *) printf 'Unknown prefetch dependency: %s\n' "${dependency}" >&2; return 1 ;;
    esac
    source_dir="${deps_dir}/${name}-src"
    prefetch_github_archive "${ROOT}/${source_dir}" "https://github.com/${repo}/archive/refs/tags/${ref}.tar.gz"
    options+="${options:+;}-DFETCHCONTENT_SOURCE_DIR_${dependency}=/src/${source_dir}"
  done
  PACKAGE_CMAKE_ARGS+=("-DCONFIGURE_OPTIONS=${options}")
}

