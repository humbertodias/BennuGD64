# shellcheck shell=bash
# Sourced by scripts/build.sh.

PACKAGE_RUNNER=(cmake)
PACKAGE_CMAKE_ARGS=()
PACKAGE_DOCKER_ARGS=(-e GRADLE_USER_HOME=/src/build-android-gradle -e ANDROID_USER_HOME=/tmp/android)
PACKAGE_CMAKE_ARGS+=("-DCONFIGURE_OPTIONS=-DANDROID_PLATFORM=android-${ANDROID_API:-28}")
source "${ROOT}/ports/shared/scripts/cmake-package.sh"
