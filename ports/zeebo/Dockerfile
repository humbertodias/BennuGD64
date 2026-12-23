# check=skip=InvalidDefaultArgInFrom
# Zeebo (Tectoy) homebrew toolchain (linux/amd64).
#   cmake -P scripts/build.cmake zeebo image   (build args come from versions.env)
#   docker run --platform linux/amd64 --rm -v "$PWD":/src -w /src \
#     bennugd64-zeebo cmake --preset zeebo-arm
#
# Toolchain only: does not clone this repo or bake Bennu into the image.
# Compiler, newlib, Wine, and elf2mod come from hldtux/zeebo-sdk, built from
# https://github.com/humbertodias/docker-brew-sdk

ARG BASE_IMAGE
FROM ${BASE_IMAGE}

ENV DEBIAN_FRONTEND=noninteractive \
    PLATFORM=zeebo \
    PATH="/opt/zeebo/bin:${PATH}" \
    ZEEBO_TOOLCHAIN=/opt/zeebo

# The base image ships CMake 3.22; install the release pinned in versions.env.
ARG CMAKE_VERSION
COPY shared/scripts/install-cmake.sh /tmp/
RUN apt-get update \
    && apt-get install -y --no-install-recommends ca-certificates curl \
    && rm -rf /var/lib/apt/lists/* \
    && sh /tmp/install-cmake.sh && rm /tmp/install-cmake.sh

WORKDIR /src
CMD ["bash"]
