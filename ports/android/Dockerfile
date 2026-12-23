# Android NDK + SDK toolchain (linux/amd64: NDK host tools are x86_64).
# The build args come from versions.env: cmake -P scripts/build.cmake android image
#   docker run --platform linux/amd64 --rm -v "$PWD":/src -w /src \
#     bennugd64-android cmake --preset android-arm64

FROM ubuntu:22.04

ARG ANDROID_NDK_VERSION
ARG ANDROID_CMDLINE_TOOLS
ARG ANDROID_COMPILE_SDK
ARG ANDROID_BUILD_TOOLS
ARG GRADLE_VERSION

ENV DEBIAN_FRONTEND=noninteractive \
    PLATFORM=android \
    ANDROID_HOME=/opt/android-sdk \
    ANDROID_SDK_ROOT=/opt/android-sdk

ENV ANDROID_NDK=${ANDROID_HOME}/ndk/${ANDROID_NDK_VERSION} \
    ANDROID_NDK_HOME=${ANDROID_HOME}/ndk/${ANDROID_NDK_VERSION}

RUN apt-get update && apt-get install -y --no-install-recommends \
        ca-certificates \
        curl \
        git \
        ninja-build \
        openjdk-17-jdk-headless \
        python3 \
        unzip \
        wget \
        zip \
        build-essential \
        pkg-config \
    && rm -rf /var/lib/apt/lists/* \
    && git config --system --add safe.directory '*' \
    && ln -sfn "$(dirname "$(dirname "$(readlink -f "$(command -v java)")")")" /usr/lib/jvm/java-17 \
    && test -x /usr/lib/jvm/java-17/bin/java

# Ubuntu 22.04 ships CMake 3.22; the presets need the release pinned in versions.env.
ARG CMAKE_VERSION
COPY shared/scripts/install-cmake.sh /tmp/
RUN sh /tmp/install-cmake.sh && rm /tmp/install-cmake.sh

ENV JAVA_HOME=/usr/lib/jvm/java-17
ENV PATH="${JAVA_HOME}/bin:${ANDROID_HOME}/cmdline-tools/latest/bin:${ANDROID_HOME}/platform-tools:/opt/gradle/bin:${PATH}"

RUN mkdir -p ${ANDROID_HOME}/cmdline-tools \
    && cd ${ANDROID_HOME}/cmdline-tools \
    && wget -q "https://dl.google.com/android/repository/commandlinetools-linux-${ANDROID_CMDLINE_TOOLS}_latest.zip" -O cmdline-tools.zip \
    && unzip -q cmdline-tools.zip \
    && mv cmdline-tools latest \
    && rm cmdline-tools.zip \
    && (yes | sdkmanager --sdk_root=${ANDROID_HOME} --licenses >/dev/null || true) \
    && sdkmanager --sdk_root=${ANDROID_HOME} \
        "platform-tools" \
        "build-tools;${ANDROID_BUILD_TOOLS}" \
        "platforms;android-${ANDROID_COMPILE_SDK}" \
        "ndk;${ANDROID_NDK_VERSION}" \
    && chmod -R a+rX ${ANDROID_HOME} \
    && wget -q "https://services.gradle.org/distributions/gradle-${GRADLE_VERSION}-bin.zip" -O /tmp/gradle.zip \
    && unzip -q /tmp/gradle.zip -d /opt \
    && mv /opt/gradle-${GRADLE_VERSION} /opt/gradle \
    && rm /tmp/gradle.zip \
    && chmod -R a+rX /opt/gradle

WORKDIR /src
CMD ["bash"]
