#!/bin/sh
# Install the Kitware CMake release given by CMAKE_VERSION (from versions.env) into /opt
# and link it into /usr/local/bin. Needs curl and a glibc base image.
set -eu
version="${CMAKE_VERSION:?set CMAKE_VERSION from versions.env}"
case "$(uname -m)" in
  x86_64) arch=x86_64 ;;
  aarch64|arm64) arch=aarch64 ;;
  *) echo "unsupported cmake host arch: $(uname -m)" >&2; exit 1 ;;
esac
name="cmake-${version}-linux-${arch}"
curl -fsSL --retry 3 -o /tmp/cmake.tgz \
  "https://github.com/Kitware/CMake/releases/download/v${version}/${name}.tar.gz"
tar -xzf /tmp/cmake.tgz -C /opt
rm /tmp/cmake.tgz
ln -sfn "/opt/${name}/bin/"* /usr/local/bin/
cmake --version
