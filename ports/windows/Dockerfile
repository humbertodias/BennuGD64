# MinGW-w64 toolchain for Windows x86_64. No Windows host or MSYS2 required.
# gcc/g++ build the host bgdc that writes a native game's C (cmake/HostBgdc.cmake).
# The build args come from versions.env: cmake -P scripts/build.cmake windows image
#   docker run --rm -v "$PWD":/src -w /src bennugd64-windows cmake --preset windows-static

FROM ubuntu:22.04

ENV DEBIAN_FRONTEND=noninteractive \
    PLATFORM=windows \
    CMAKE_TOOLCHAIN_FILE=/src/ports/windows/cmake/mingw-w64-x86_64.cmake

RUN apt-get update && apt-get install -y --no-install-recommends \
        ca-certificates \
        curl \
        git \
        ninja-build \
        pkg-config \
        python3 \
        zip \
        gcc \
        g++ \
        gcc-mingw-w64-x86-64 \
        g++-mingw-w64-x86-64 \
        binutils-mingw-w64-x86-64 \
        mingw-w64-tools \
    && rm -rf /var/lib/apt/lists/* \
    && git config --system --add safe.directory '*' \
    && (update-alternatives --set x86_64-w64-mingw32-gcc /usr/bin/x86_64-w64-mingw32-gcc-posix || true) \
    && (update-alternatives --set x86_64-w64-mingw32-g++ /usr/bin/x86_64-w64-mingw32-g++-posix || true)

# Ubuntu 22.04 ships CMake 3.22; the presets need the release pinned in versions.env.
ARG CMAKE_VERSION
COPY shared/scripts/install-cmake.sh /tmp/
RUN sh /tmp/install-cmake.sh && rm /tmp/install-cmake.sh

WORKDIR /src
CMD ["bash"]
