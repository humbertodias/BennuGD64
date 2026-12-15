# shellcheck shell=bash
# Sourced by scripts/build.sh.

echo "image: ${IMAGE}"
echo "preset: android-host + android-arm64"
echo "version: ${BENNUGD_VERSION}"
scrub_fetchcontent "${ROOT}/build-android-host/_deps"
scrub_fetchcontent "${ROOT}/build-android-arm64/_deps"
"${DOCKER_RUN[@]}" --rm \
  -u "$(id -u):$(id -g)" \
  -v "${ROOT}:/src" \
  -w /src \
  -e HOME=/tmp \
  -e GRADLE_USER_HOME=/src/build-android-gradle \
  -e ANDROID_USER_HOME=/tmp/android \
  -e BENNUGD_VERSION="${BENNUGD_VERSION}" \
  -e BUILD_TYPE="${BUILD_TYPE:-Release}" \
  -e ZLIB_VERSION="${ZLIB_VERSION:-1.3.1}" \
  -e LIBPNG_VERSION="${LIBPNG_VERSION:-1.6.47}" \
  -e SDL3_REF="${SDL3_REF:-release-3.4.14}" \
  -e SDL3_MIXER_REF="${SDL3_MIXER_REF:-release-3.2.4}" \
  -e ANDROID_API="${ANDROID_API:-28}" \
  "${IMAGE}" \
  bash -c 'set -euo pipefail
    HOST_BUILD=/src/build-android-host
    NDK_BUILD=/src/build-android-arm64
    APK_WORK=/src/build-android-apk
    STAGE=/src/dist/android-arm64-static
    FETCH_DIR="${HOST_BUILD}/_deps"
    JNI="${APK_WORK}/app/src/main/jniLibs/arm64-v8a"
    COMMON=(
      -DBENNUGD_VERSION="${BENNUGD_VERSION}"
      -DBENNUGD_ZLIB_VERSION="${ZLIB_VERSION}"
      -DBENNUGD_LIBPNG_VERSION="${LIBPNG_VERSION}"
      -DBENNUGD_SDL3_REF="${SDL3_REF}"
      -DBENNUGD_SDL3_MIXER_REF="${SDL3_MIXER_REF}"
    )
    cmake --preset android-host "${COMMON[@]}"
    cmake --build --preset android-host
    /src/ports/shared/scripts/compile-web-demos.sh "${HOST_BUILD}/core/bgdc/src/bgdc"
    test -n "${ANDROID_NDK:-}"
    test -f "${ANDROID_NDK}/build/cmake/android.toolchain.cmake"
    cmake --preset android-arm64 \
      "${COMMON[@]}" \
      -DANDROID_ABI=arm64-v8a \
      -DANDROID_PLATFORM="android-${ANDROID_API}" \
      -DANDROID_STL=c++_shared \
      -DFETCHCONTENT_SOURCE_DIR_ZLIB="${FETCH_DIR}/zlib-src"
    cmake --build --preset android-arm64
    rm -rf "${APK_WORK}"
    mkdir -p "${APK_WORK}" "${JNI}" "${APK_WORK}/app/src/main/assets" "${STAGE}"
    cp -a /src/ports/android/packaging/gradle/. "${APK_WORK}/"
    rm -rf "${APK_WORK}/.gradle" "${APK_WORK}/app/build" "${APK_WORK}/build"
    JAVA_SRC="${NDK_BUILD}/_deps/sdl3-src/android-project/app/src/main/java"
    test -d "${JAVA_SRC}"
    mkdir -p "${APK_WORK}/app/src/main"
    cp -a "${JAVA_SRC}" "${APK_WORK}/app/src/main/"
    mkdir -p "${JNI}"
    copy_jni() {
      local name="$1" required="${2:-1}" search="${3:-${NDK_BUILD}}" f="" cand
      for cand in \
        "${search}/${name}" \
        "${search}/src/${name}" \
        "${search}/lib/${name}"
      do
        if [[ -e "${cand}" ]]; then
          f="${cand}"
          break
        fi
      done
      if [[ -z "${f}" ]]; then
        f="$(find "${search}" \( -type f -o -type l \) -name "${name}" | grep -v /CMakeFiles/ | head -n 1 || true)"
      fi
      if [[ -z "${f}" ]]; then
        if [[ "${required}" == "1" ]]; then
          echo "missing ${name} under ${search}" >&2
          exit 1
        fi
        return 0
      fi
      cp -L "${f}" "${JNI}/"
    }
    copy_jni libmain.so 1 "${NDK_BUILD}/core/bgdi"
    copy_jni libSDL3.so 1 "${NDK_BUILD}/_deps/sdl3-build"
    copy_jni libhidapi.so 0 "${NDK_BUILD}/_deps/sdl3-build"
    CXX_SO=""
    PREBUILT=""
    for host in linux-x86_64 linux-aarch64; do
      if [[ -d "${ANDROID_NDK}/toolchains/llvm/prebuilt/${host}" ]]; then
        PREBUILT="${ANDROID_NDK}/toolchains/llvm/prebuilt/${host}"
        break
      fi
    done
    if [[ -z "${PREBUILT}" ]]; then
      echo "missing NDK llvm prebuilt under ${ANDROID_NDK}/toolchains/llvm/prebuilt" >&2
      exit 1
    fi
    for cand in \
      "${PREBUILT}/sysroot/usr/lib/aarch64-linux-android/libc++_shared.so" \
      "${PREBUILT}/sysroot/usr/lib/aarch64-linux-android/${ANDROID_API}/libc++_shared.so"
    do
      if [[ -f "${cand}" ]]; then
        CXX_SO="${cand}"
        break
      fi
    done
    if [[ -z "${CXX_SO}" ]]; then
      echo "missing libc++_shared.so in ${PREBUILT}" >&2
      exit 1
    fi
    cp -L "${CXX_SO}" "${JNI}/"
    mkdir -p "${APK_WORK}/app/src/main/assets"
    cp /src/ports/shared/assets/demos/*.dcb "${APK_WORK}/app/src/main/assets/"
    cp /src/ports/shared/assets/demos/hello.dcb "${APK_WORK}/app/src/main/assets/main.dcb"
    printf "sdk.dir=%s\n" "${ANDROID_HOME}" > "${APK_WORK}/local.properties"
    mkdir -p "${GRADLE_USER_HOME}" "${HOME}" "${ANDROID_USER_HOME:-/tmp/android}"
    ( cd "${APK_WORK}" && gradle --no-daemon --no-watch-fs assembleDebug )
    APK="$(echo "${APK_WORK}"/app/build/outputs/apk/debug/*.apk)"
    test -s "${APK}"
    cmake --install "${NDK_BUILD}" --prefix "${STAGE}"
    cp "${APK}" "${STAGE}/bennugd64.apk"
    cp "${JNI}/"* "${STAGE}/" 2>/dev/null || true
    test -s "${STAGE}/bennugd64.apk"
    test -s "${STAGE}/libmain.so"
  '
