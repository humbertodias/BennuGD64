#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."

if [[ -f versions.env ]]; then
  set -a
  source ./versions.env
  set +a
fi

# The CMake launcher supplies one command at a time. Run it with inherited terminal streams.
step=0
while :; do
  plan="$(cmake "-DSTEP=${step}" -P ports/shared/cmake/Launcher.cmake -- "$@")"
  command=(cmake -E env)
  {
    IFS= read -r action
    while IFS= read -r arg; do
      [[ -z "${arg}" ]] || printf -v arg '%b' "${arg}"
      command+=("${arg}")
    done
  } <<< "${plan}"
  if [[ "${action}" == exec ]]; then
    exec "${command[@]}"
  fi
  "${command[@]}"
  step=$((step + 1))
done
