# Native Linux toolchain.
# The build args come from versions.env: cmake -P scripts/build.cmake linux image

FROM ubuntu:22.04 AS linux

ENV DEBIAN_FRONTEND=noninteractive \
    PLATFORM=linux

RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential \
        ca-certificates \
        curl \
        git \
        ninja-build \
        pkg-config \
        python3 \
        zip \
        libx11-dev \
        libxext-dev \
        libxrandr-dev \
        libxcursor-dev \
        libxi-dev \
        libxfixes-dev \
        libxss-dev \
        libxtst-dev \
        libgl1-mesa-dev \
        libgles2-mesa-dev \
        libegl1-mesa-dev \
        libasound2-dev \
        libpulse-dev \
        libibus-1.0-dev \
        libudev-dev \
        libdbus-1-dev \
        libwayland-dev \
        libxkbcommon-dev \
        libdrm-dev \
        libgbm-dev \
        libsamplerate0-dev \
    && rm -rf /var/lib/apt/lists/* \
    && git config --system --add safe.directory '*'

# Ubuntu 22.04 ships CMake 3.22; the presets need the release pinned in versions.env.
ARG CMAKE_VERSION
COPY shared/scripts/install-cmake.sh /tmp/
RUN sh /tmp/install-cmake.sh && rm /tmp/install-cmake.sh

WORKDIR /src
CMD ["bash"]
