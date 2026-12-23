#!/usr/bin/env bash
# Ad-hoc sign every Mach-O of a staged macOS build, then check the signatures.
# Apple's install_name_tool re-signs; osxcross's does not, and macOS on Apple
# Silicon kills a process whose pages do not match its signature. Executables
# get disable-library-validation so @rpath dylibs can load after a download
# (Gatekeeper library policy).
# Signer: rcodesign (apple-codesign) outside macOS, codesign on macOS.
set -euo pipefail

STAGE="${1:?usage: $0 <install-prefix>}"
SCRIPTS="$(cd "$(dirname "$0")" && pwd)"
ENTITLEMENTS="${SCRIPTS}/macos-disable-library-validation.plist"

if [[ "$(uname)" == Darwin ]] && command -v codesign >/dev/null 2>&1; then
  sign_lib() { codesign --force --sign - --timestamp=none "$1"; }
  sign_bin() {
    codesign --force --sign - --timestamp=none --entitlements "${ENTITLEMENTS}" "$1"
  }
elif command -v rcodesign >/dev/null 2>&1; then
  # rcodesign is verbose: show its output only when it fails.
  rcs() {
    local out
    out="$(rcodesign sign "$@" 2>&1)" || { printf '%s\n' "${out}" >&2; return 1; }
  }
  sign_lib() { rcs "$1"; }
  sign_bin() { rcs --entitlements-xml-file "${ENTITLEMENTS}" "$1"; }
else
  echo "codesign: neither rcodesign nor codesign found" >&2
  exit 1
fi

is_macho() {
  local magic
  magic="$(od -An -tx4 -N4 "$1" 2>/dev/null | tr -d ' \n')"
  case "${magic}" in
    feedfacf|cffaedfe|cafebabe|bebafeca) return 0 ;;
    *) return 1 ;;
  esac
}

signed=()
while IFS= read -r -d '' f; do
  is_macho "${f}" || continue
  echo "codesign: ${f}"
  case "${f}" in
    *.dylib|*.so|*.bundle) sign_lib "${f}" ;;
    *) sign_bin "${f}" ;;
  esac
  signed+=("${f}")
done < <(find "${STAGE}" -type f -print0 | sort -z)

if [[ ${#signed[@]} -eq 0 ]]; then
  echo "codesign: no Mach-O files in ${STAGE}" >&2
  exit 1
fi

# The page hashes must match the signature, or macOS on Apple Silicon kills the process.
python3 "${SCRIPTS}/macho_signature_check.py" "${signed[@]}"
