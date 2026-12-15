# shellcheck shell=bash
# Sourced by scripts/build.sh.

# FetchContent *-subbuild embeds the configure-time absolute path. A cache
# from the GitHub runner or a host configure will not work at /src in Docker.
scrub_fetchcontent() {
  local d="$1"
  [[ -d "${d}" ]] || return 0
  find "${d}" -mindepth 1 -maxdepth 1 -type d \
    \( -name '*-subbuild' -o -name '*-build' -o -name '*-tmp' \) \
    -exec rm -rf {} +
}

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

