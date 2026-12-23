# osxcross → Darwin (Intel / Apple Silicon). Linux host only.
# Apple’s SDK is not in this repo: the image build downloads MacOSX*.sdk.tar.xz
# (Xcode license: https://www.apple.com/legal/sla/docs/xcode.pdf).
#
#   cmake -P scripts/build.cmake macos-x86_64-static
#   cmake -P scripts/build.cmake macos-arm64-static
#
# SDL3 is FetchContent (not osxcross-macports libsdl2).
# MacOSX 15.x libc++ needs Clang 16+; Ubuntu 22.04’s Clang 14 fails with
#   bad_alloc : public exception

FROM ubuntu:24.04

ARG MACOSX_SDK
ARG MACOSX_SDK_SHA256
ARG OSX_VERSION_MIN
ARG CMAKE_VERSION

ENV DEBIAN_FRONTEND=noninteractive \
    PLATFORM=macos \
    OSXCROSS_ROOT=/opt/osxcross \
    OSX_VERSION_MIN=${OSX_VERSION_MIN} \
    MACOSX_DEPLOYMENT_TARGET=${OSX_VERSION_MIN} \
    CC=clang-18 \
    CXX=clang++-18 \
    PATH=/usr/lib/llvm-18/bin:/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin

RUN apt-get update && apt-get install -y --no-install-recommends \
        ca-certificates \
        clang-18 \
        cmake \
        cpio \
        curl \
        g++ \
        git \
        libbz2-dev \
        libssl-dev \
        libxml2-dev \
        liblzma-dev \
        lld-18 \
        llvm-18 \
        make \
        ninja-build \
        patch \
        pkg-config \
        python3 \
        uuid-dev \
        wget \
        xz-utils \
        zlib1g-dev \
    && rm -rf /var/lib/apt/lists/* \
    && ln -sfn /usr/bin/clang-18 /usr/local/bin/clang \
    && ln -sfn /usr/bin/clang++-18 /usr/local/bin/clang++ \
    && git config --system --add safe.directory '*'

WORKDIR /opt
RUN git clone --depth 1 https://github.com/tpoechtrager/osxcross.git osxcross \
    && mkdir -p /opt/osxcross/tarballs \
    && curl -fsSL -o /opt/osxcross/tarballs/MacOSX${MACOSX_SDK}.sdk.tar.xz \
         "https://github.com/joseluisq/macosx-sdks/releases/download/${MACOSX_SDK}/MacOSX${MACOSX_SDK}.sdk.tar.xz" \
    && echo "${MACOSX_SDK_SHA256}  /opt/osxcross/tarballs/MacOSX${MACOSX_SDK}.sdk.tar.xz" | sha256sum -c - \
    && cd /opt/osxcross \
    && UNATTENDED=1 OSX_VERSION_MIN="${OSX_VERSION_MIN}" \
         CC=clang-18 CXX=clang++-18 ./build.sh \
    && rm -rf /opt/osxcross/build /opt/osxcross/tarballs /opt/osxcross/.git \
    && SDK_DIR="$(echo /opt/osxcross/target/SDK/MacOSX*.sdk | awk '{print $1}')" \
    && test -d "${SDK_DIR}" \
    && ln -sfn "${SDK_DIR}" /opt/osxcross/target/SDK/MacOSX.sdk

ENV SDKROOT=/opt/osxcross/target/SDK/MacOSX.sdk \
    PATH=/opt/osxcross/target/bin:/usr/lib/llvm-18/bin:/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin

# SDL3 3.4 needs CMake 3.24+; keep a current Kitware binary.
ARG CMAKE_VERSION
COPY shared/scripts/install-cmake.sh /tmp/
RUN sh /tmp/install-cmake.sh && rm /tmp/install-cmake.sh

# Ad-hoc signer for Mach-O after install_name_tool (osxcross cctools do not re-sign):
# rcodesign (apple-codesign), used by ports/macos/scripts/codesign.sh.
# rcodesign reads every RCODESIGN_* variable as a setting and rejects unknown ones: do not use that prefix.
ARG APPLE_CODESIGN_VERSION
ARG APPLE_CODESIGN_SHA256_X86_64
ARG APPLE_CODESIGN_SHA256_AARCH64
RUN arch="$(uname -m)" \
    && case "${arch}" in \
         x86_64) rarch=x86_64; sha="${APPLE_CODESIGN_SHA256_X86_64}" ;; \
         aarch64|arm64) rarch=aarch64; sha="${APPLE_CODESIGN_SHA256_AARCH64}" ;; \
         *) echo "unsupported rcodesign host arch: ${arch}" >&2; exit 1 ;; \
       esac \
    && name="apple-codesign-${APPLE_CODESIGN_VERSION}-${rarch}-unknown-linux-musl" \
    && curl -fsSL --retry 3 -o "/tmp/${name}.tar.gz" \
         "https://github.com/indygreg/apple-platform-rs/releases/download/apple-codesign%2F${APPLE_CODESIGN_VERSION}/${name}.tar.gz" \
    && echo "${sha}  /tmp/${name}.tar.gz" | sha256sum -c - \
    && tar -xzf "/tmp/${name}.tar.gz" -C /tmp \
    && install -m755 "/tmp/${name}/rcodesign" /usr/local/bin/rcodesign \
    && rm -rf "/tmp/${name}" "/tmp/${name}.tar.gz" \
    && rcodesign --version

WORKDIR /src
CMD ["bash"]
