CMAKE_MINIMUM_REQUIRED(VERSION 3.16)

# Must run before project() so the wasi-sdk toolchain can set CMAKE_SYSTEM_NAME.
#   cmake -B build-wasi -DBENNUGD_WASI=ON
#   cmake --build build-wasi --target bgdc
option (BENNUGD_WASI "Cross-compile bgdc to wasm32-wasip1 (downloads wasi-sdk if needed)" OFF)
if (BENNUGD_WASI)
  include (${CMAKE_CURRENT_LIST_DIR}/ports/wasi/cmake/FetchWasiSdk.cmake)
endif ()

project (BennuGD)

# This codebase predates C23; GCC 15+ defaults to C23 where () means (void).
set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)

# GCC 14+ / Clang treat classic C pointer mismatches as errors; keep them as warnings.
# Sources are UTF-8 (Spanish/Portuguese comments and copyright).
if (CMAKE_C_COMPILER_ID STREQUAL "GNU" OR CMAKE_C_COMPILER_ID MATCHES "Clang")
  add_compile_options(
    -finput-charset=UTF-8
    -Wno-error=incompatible-pointer-types
    -Wno-error=int-conversion
  )
endif ()
if (CMAKE_C_COMPILER_ID STREQUAL "GNU")
  add_compile_options(
    -Wno-error=pointer-to-int-cast
    -Wno-error=int-to-pointer-cast
  )
elseif (CMAKE_C_COMPILER_ID MATCHES "Clang")
  add_compile_options(
    -Wno-error=void-pointer-to-int-cast
    -Wno-error=int-to-void-pointer-cast
    -Wno-error=pointer-to-int-cast
  )
elseif (MSVC)
  add_compile_options(/utf-8)
endif()

# osxcross: SDL @available needs compiler-rt. Do not link_libraries() globally —
# SDL3's export(SDL3-static) would then require this target in an export set.
if (APPLE AND CMAKE_HOST_SYSTEM_NAME STREQUAL "Linux" AND NOT BENNUGD_OSXCROSS_COMPILER_RT)
  add_library (bennugd_osxcross_rt STATIC ports/shared/cmake/osxcross_isplatformversion.c)
  set_target_properties (bennugd_osxcross_rt PROPERTIES POSITION_INDEPENDENT_CODE ON)
endif ()

option (STATIC_MODULES "Build modules as static libraries linked into bgdi" ON)
option (INTERPRETER_ONLY "Generate only the bgdi executable" OFF)
option (COMPILER_ONLY "Generate only the bgdc executable" OFF)
option (USE_LIBDES "Use bundled DES instead of OpenSSL" OFF)
option (NO_SOUND "Disable sound support" OFF)

if (EMSCRIPTEN)
  include (${CMAKE_SOURCE_DIR}/ports/wasm/cmake/platform.cmake)
endif ()
if (ANDROID)
  include (${CMAKE_SOURCE_DIR}/ports/android/cmake/platform.cmake)
endif ()
if (NINTENDO_SWITCH)
  include (${CMAKE_SOURCE_DIR}/ports/switch/cmake/platform.cmake)
  option (BENNUGD_SWITCH_PACKAGE "Build and install a Switch NRO with demo games" OFF)
endif ()
if (PLATFORM_DREAMCAST OR DREAMCAST)
  include (${CMAKE_SOURCE_DIR}/ports/dreamcast/cmake/platform.cmake)
  option (BENNUGD_DREAMCAST_PACKAGE "Build and install a Dreamcast CDI with demo games" OFF)
endif ()
if (PLATFORM_PSP OR PSP)
  include (${CMAKE_SOURCE_DIR}/ports/psp/cmake/platform.cmake)
  option (BENNUGD_PSP_PACKAGE "Build and install a PSP EBOOT.PBP with demo games" OFF)
endif ()
if (PLATFORM_VITA OR VITA)
  include (${CMAKE_SOURCE_DIR}/ports/vita/cmake/platform.cmake)
  option (BENNUGD_VITA_PACKAGE "Build and install a Vita VPK with the bundled demo" OFF)
endif ()
if (CMAKE_SYSTEM_NAME STREQUAL "tvOS")
  include (${CMAKE_SOURCE_DIR}/ports/tvos/cmake/platform.cmake)
endif ()
if (CMAKE_SYSTEM_NAME STREQUAL "iOS")
  include (${CMAKE_SOURCE_DIR}/ports/ios/cmake/platform.cmake)
endif ()
if (PLATFORM_PS2 OR PS2)
  include (${CMAKE_SOURCE_DIR}/ports/ps2/cmake/platform.cmake)
  option (BENNUGD_PS2_PACKAGE "Build and install a bootable PS2 ISO" OFF)
endif ()
if (PLATFORM_PS3 OR PS3)
  include (${CMAKE_SOURCE_DIR}/ports/ps3/cmake/platform.cmake)
  option (BENNUGD_PS3_PACKAGE "Build and install a PS3 PKG with demo games" OFF)
endif ()
if (PLATFORM_PS4 OR PS4)
  include (${CMAKE_SOURCE_DIR}/ports/ps4/cmake/platform.cmake)
  option (BENNUGD_PS4_PACKAGE "Build and install a PS4 PKG with demo games" OFF)
endif ()
if (PLATFORM_PS5 OR PS5)
  include (${CMAKE_SOURCE_DIR}/ports/ps5/cmake/platform.cmake)
endif ()
if (PLATFORM_XBOX360 OR XBOX360)
  include (${CMAKE_SOURCE_DIR}/ports/xbox360/cmake/platform.cmake)
endif ()
if (PLATFORM_XBOX OR XBOX)
  include (${CMAKE_SOURCE_DIR}/ports/xbox/cmake/platform.cmake)
endif ()
if (PLATFORM_PANDORA OR OPENPANDORA)
  include (${CMAKE_SOURCE_DIR}/ports/pandora/cmake/platform.cmake)
endif ()
if (PLATFORM_ZEEBO OR ZEEBO)
  include (${CMAKE_SOURCE_DIR}/ports/zeebo/cmake/platform.cmake)
endif ()
if (NINTENDO_WII OR PLATFORM_WII)
  include (${CMAKE_SOURCE_DIR}/ports/wii/cmake/platform.cmake)
  option (BENNUGD_WII_PACKAGE "Build and install a Wii homebrew package" OFF)
endif ()
if (CMAKE_SYSTEM_NAME MATCHES "WASI" OR CMAKE_C_COMPILER_TARGET MATCHES "wasm32-wasi")
  include (${CMAKE_SOURCE_DIR}/ports/wasi/cmake/platform.cmake)
endif ()
option (BENNUGD_LIBRETRO "Build the libretro core (bennugd_libretro) instead of a standalone bgdi" OFF)
if (BENNUGD_LIBRETRO)
  include (${CMAKE_SOURCE_DIR}/ports/libretro/cmake/platform.cmake)
endif ()
option (BENNUGD_BUNDLE_DEPS "Download and build zlib, libpng, SDL3 and SDL3_mixer via CMake FetchContent" ON)
option (BENNUGD_STATIC_DEPS "Prefer statically linked third-party libraries" OFF)
set (BENNUGD_VERSION "" CACHE STRING "Release version (empty = git tag such as 1.2.3, else git describe)")

# gcw0 / embedded default remains static modules.
if (STATIC_MODULES)
  add_definitions (-D__STATIC__)
  set (MODULES "STATIC")
else ()
  set (MODULES "SHARED")
  # Static in-tree libs (e.g. des) and objects must be PIC to link into .so/.dylib.
  set (CMAKE_POSITION_INDEPENDENT_CODE ON)
  # Shared modules resolve next to themselves; libbgdrtm resolves next to bgdi
  # and one directory up from modules/.
  if (NOT WIN32)
    if (APPLE)
      set (_bennugd_rpath "@loader_path;@loader_path/modules;@loader_path/..")
    else ()
      set (_bennugd_rpath "\$ORIGIN;\$ORIGIN/modules;\$ORIGIN/..")
    endif ()
    set (CMAKE_BUILD_RPATH "${_bennugd_rpath}")
    set (CMAKE_INSTALL_RPATH "${_bennugd_rpath}")
    set (CMAKE_BUILD_RPATH_USE_ORIGIN TRUE)
  endif ()
endif ()

if (NO_SOUND)
  add_definitions (-DNO_SOUND)
endif ()

if (BENNUGD_BUNDLE_DEPS)
  set (BENNUGD_STATIC_DEPS ON)
endif ()

if (BENNUGD_STATIC_DEPS)
  if (CMAKE_VERSION VERSION_GREATER_EQUAL "3.24")
    set (CMAKE_FIND_LIBRARY_PREFER_STATIC ON)
  endif ()
  set (OPENSSL_USE_STATIC_LIBS TRUE)
  # Prefer static zlib/libpng when CMake supports the hints (3.24+).
  set (ZLIB_USE_STATIC_LIBS TRUE)
  set (PNG_USE_STATIC_LIBS TRUE)
endif ()

if (EMSCRIPTEN)
  add_definitions (-DTARGET_EMSCRIPTEN)
elseif (ANDROID)
  add_definitions (-DTARGET_ANDROID)
elseif (NINTENDO_SWITCH)
  add_definitions (-DTARGET_SWITCH)
elseif (PLATFORM_DREAMCAST OR DREAMCAST)
  add_definitions (-DTARGET_DC)
elseif (PLATFORM_PSP OR PSP)
  add_definitions (-DTARGET_PSP)
elseif (PLATFORM_VITA OR VITA)
  add_definitions (-DTARGET_VITA)
elseif (CMAKE_SYSTEM_NAME STREQUAL "tvOS")
  add_definitions (-DTARGET_TVOS)
elseif (CMAKE_SYSTEM_NAME STREQUAL "iOS")
  add_definitions (-DTARGET_IOS)
elseif (PLATFORM_PS2 OR PS2)
  add_definitions (-DTARGET_PS2)
elseif (PLATFORM_PS3 OR PS3)
  add_definitions (-DTARGET_PS3)
elseif (PLATFORM_PS4 OR PS4)
  add_definitions (-DTARGET_PS4)
elseif (PLATFORM_PS5 OR PS5)
  add_definitions (-DTARGET_PS5)
elseif (PLATFORM_XBOX360 OR XBOX360)
  add_definitions (-DTARGET_XBOX360)
elseif (PLATFORM_XBOX OR XBOX)
  add_definitions (-DTARGET_XBOX)

elseif (PLATFORM_PANDORA OR OPENPANDORA)
  add_definitions (-DTARGET_PANDORA)
elseif (PLATFORM_ZEEBO OR ZEEBO)
  add_definitions (-DTARGET_ZEEBO)
elseif (NINTENDO_WII OR PLATFORM_WII)
  add_definitions (-DTARGET_WII)
elseif (CMAKE_SYSTEM_NAME MATCHES "WASI")
  add_definitions (-DTARGET_WASI)
elseif (${CMAKE_SYSTEM_NAME} MATCHES "Linux")
  add_definitions (-DTARGET_LINUX)
endif()

if (${CMAKE_SYSTEM_NAME} MATCHES "Darwin")
  add_definitions (-DTARGET_MAC)
endif()

if (WIN32 AND NOT PLATFORM_XBOX AND NOT XBOX AND NOT PLATFORM_XBOX360 AND NOT XBOX360)
  add_definitions (-DTARGET_WIN32 -D_CRT_SECURE_NO_WARNINGS -D_USE_MATH_DEFINES)
endif ()

if (MINGW)
  add_link_options (-static-libgcc)
endif ()

if (MSVC)
  set (CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif ()

if (BENNUGD_BUNDLE_DEPS)
  include (${CMAKE_SOURCE_DIR}/cmake/FetchDeps.cmake)
else ()
  if (NOT COMPILER_ONLY)
    find_package (SDL3 REQUIRED CONFIG)
    if (NOT NO_SOUND)
      find_package (SDL3_mixer REQUIRED CONFIG)
    endif ()
    find_package (PNG REQUIRED)
  endif ()
  find_package (ZLIB REQUIRED)
endif ()

if (TARGET bennugd_zlib_hdr)
  link_libraries (bennugd_zlib_hdr)
endif ()
if (PLATFORM_PS3 OR PS3)
  bennugd_ps3_engine_zlib_includes ()
endif ()

if (USE_LIBDES)
  add_definitions (-DUSE_LIBDES)
  include_directories (${CMAKE_SOURCE_DIR}/3rdparty/des-4.04b)
else ()
  find_package(OpenSSL REQUIRED)
  add_definitions (-DUSE_OPENSSL)
endif ()

# Temporary: map many SDL2 symbol names while structural API breaks are fixed.
if (NOT COMPILER_ONLY)
  add_definitions (-DSDL_ENABLE_OLD_NAMES)
endif ()

# Propagate SDL3 headers project-wide (bgdc includes module exports that need SDL.h).
# SDL3::SDL3 may not set INTERFACE_INCLUDE_DIRECTORIES; SDL3::Headers does.
if (TARGET SDL3::Headers)
  get_target_property (_SDL3_INC SDL3::Headers INTERFACE_INCLUDE_DIRECTORIES)
  if (_SDL3_INC)
    include_directories (${_SDL3_INC})
  endif ()
endif ()

# Prefer the static SDL/mixer targets when requested and available.
set (BENNUGD_SDL3_TARGET SDL3::SDL3)
if (NOT ANDROID AND BENNUGD_STATIC_DEPS AND TARGET SDL3::SDL3-static)
  set (BENNUGD_SDL3_TARGET SDL3::SDL3-static)
endif ()
set (BENNUGD_SDL3_MIXER_TARGET SDL3_mixer::SDL3_mixer)
if (BENNUGD_STATIC_DEPS AND TARGET SDL3_mixer::SDL3_mixer-static)
  set (BENNUGD_SDL3_MIXER_TARGET SDL3_mixer::SDL3_mixer-static)
endif ()

# Compat helpers (surface format accessors, etc.)
include_directories (
  ${CMAKE_SOURCE_DIR}/modules/libvideo
  ${ZLIB_INCLUDE_DIRS}
)

set (BENNUGD_GIT_HEADER "${CMAKE_BINARY_DIR}/generated/bennugd_git.h")
execute_process (
  COMMAND "${CMAKE_COMMAND}"
    -DGIT_DIR=${CMAKE_SOURCE_DIR}
    -DOUT=${BENNUGD_GIT_HEADER}
    -DBENNUGD_VERSION=${BENNUGD_VERSION}
    -P ${CMAKE_SOURCE_DIR}/cmake/git_id.cmake
)
add_custom_target (
  bennugd_git_header
  COMMAND "${CMAKE_COMMAND}"
    -DGIT_DIR=${CMAKE_SOURCE_DIR}
    -DOUT=${BENNUGD_GIT_HEADER}
    -DBENNUGD_VERSION=${BENNUGD_VERSION}
    -P ${CMAKE_SOURCE_DIR}/cmake/git_id.cmake
  BYPRODUCTS ${BENNUGD_GIT_HEADER}
  COMMENT "Updating version for banners and window title"
)
include_directories (${CMAKE_BINARY_DIR}/generated)
include (${CMAKE_BINARY_DIR}/generated/bennugd_version.cmake)
set (BENNUGD_PACKAGE_VERSION "${BENNUGD_RESOLVED_VERSION}")

if (USE_LIBDES)
  add_subdirectory (3rdparty)
endif ()
if (NOT COMPILER_ONLY)
  add_subdirectory (modules)
endif ()
if ((PLATFORM_ZEEBO OR ZEEBO) AND BENNUGD_ZEEBO_PACKAGE AND NOT BENNUGD_LIBRETRO)
  include (${CMAKE_SOURCE_DIR}/ports/zeebo/cmake/prepare-package.cmake)
endif ()
if (EMSCRIPTEN AND BENNUGD_WASM_PACKAGE AND NOT BENNUGD_LIBRETRO)
  include (${CMAKE_SOURCE_DIR}/ports/wasm/cmake/prepare-package.cmake)
endif ()
add_subdirectory (core)
if (BENNUGD_LIBRETRO)
  add_subdirectory (ports/libretro/src)
endif ()
if (NINTENDO_SWITCH AND BENNUGD_SWITCH_PACKAGE AND NOT BENNUGD_LIBRETRO AND TARGET bgdi)
  include (${CMAKE_SOURCE_DIR}/ports/switch/cmake/package.cmake)
endif ()
if ((NINTENDO_WII OR PLATFORM_WII) AND BENNUGD_WII_PACKAGE AND NOT BENNUGD_LIBRETRO AND TARGET bgdi)
  include (${CMAKE_SOURCE_DIR}/ports/wii/cmake/package.cmake)
endif ()
if ((PLATFORM_DREAMCAST OR DREAMCAST) AND BENNUGD_DREAMCAST_PACKAGE AND NOT BENNUGD_LIBRETRO AND TARGET bgdi)
  include (${CMAKE_SOURCE_DIR}/ports/dreamcast/cmake/package.cmake)
endif ()
if ((PLATFORM_PSP OR PSP) AND BENNUGD_PSP_PACKAGE AND NOT BENNUGD_LIBRETRO AND TARGET bgdi)
  include (${CMAKE_SOURCE_DIR}/ports/psp/cmake/package.cmake)
endif ()
if ((PLATFORM_VITA OR VITA) AND BENNUGD_VITA_PACKAGE AND NOT BENNUGD_LIBRETRO AND TARGET bgdi)
  include (${CMAKE_SOURCE_DIR}/ports/vita/cmake/package.cmake)
endif ()
if ((PLATFORM_PS2 OR PS2) AND BENNUGD_PS2_PACKAGE AND NOT BENNUGD_LIBRETRO AND TARGET bgdi)
  include (${CMAKE_SOURCE_DIR}/ports/ps2/cmake/package.cmake)
endif ()
if ((PLATFORM_PS3 OR PS3) AND BENNUGD_PS3_PACKAGE AND NOT BENNUGD_LIBRETRO AND TARGET bgdi)
  include (${CMAKE_SOURCE_DIR}/ports/ps3/cmake/package.cmake)
endif ()
if ((PLATFORM_PS4 OR PS4) AND BENNUGD_PS4_PACKAGE AND NOT BENNUGD_LIBRETRO AND TARGET bgdi)
  include (${CMAKE_SOURCE_DIR}/ports/ps4/cmake/package.cmake)
endif ()
if ((PLATFORM_PS5 OR PS5) AND BENNUGD_PS5_PACKAGE AND NOT BENNUGD_LIBRETRO AND TARGET bgdi)
  include (${CMAKE_SOURCE_DIR}/ports/ps5/cmake/package.cmake)
endif ()
if (ANDROID AND BENNUGD_ANDROID_PACKAGE AND NOT BENNUGD_LIBRETRO AND TARGET bgdi)
  include (${CMAKE_SOURCE_DIR}/ports/android/cmake/package.cmake)
endif ()
if ((PLATFORM_PANDORA OR OPENPANDORA) AND BENNUGD_PANDORA_PACKAGE AND NOT BENNUGD_LIBRETRO AND TARGET bgdi)
  include (${CMAKE_SOURCE_DIR}/ports/pandora/cmake/package.cmake)
endif ()
if ((PLATFORM_XBOX OR XBOX) AND BENNUGD_XBOX_PACKAGE AND NOT BENNUGD_LIBRETRO AND TARGET bgdi)
  include (${CMAKE_SOURCE_DIR}/ports/xbox/cmake/package.cmake)
endif ()
if ((PLATFORM_XBOX360 OR XBOX360) AND BENNUGD_XBOX360_PACKAGE AND NOT BENNUGD_LIBRETRO AND TARGET bgdi)
  include (${CMAKE_SOURCE_DIR}/ports/xbox360/cmake/package.cmake)
endif ()
if ((PLATFORM_ZEEBO OR ZEEBO) AND BENNUGD_ZEEBO_PACKAGE AND NOT BENNUGD_LIBRETRO AND TARGET bgdi)
  include (${CMAKE_SOURCE_DIR}/ports/zeebo/cmake/package.cmake)
endif ()
if (EMSCRIPTEN AND BENNUGD_WASM_PACKAGE AND NOT BENNUGD_LIBRETRO AND TARGET bgdi)
  include (${CMAKE_SOURCE_DIR}/ports/wasm/cmake/package.cmake)
endif ()
include (${CMAKE_SOURCE_DIR}/cmake/InstallLayout.cmake)
if ((CMAKE_SYSTEM_NAME STREQUAL "iOS" OR CMAKE_SYSTEM_NAME STREQUAL "tvOS")
    AND BENNUGD_APPLE_MOBILE_PACKAGE AND NOT BENNUGD_LIBRETRO AND TARGET bgdi)
  include (${CMAKE_SOURCE_DIR}/ports/shared/cmake/AppleMobilePackage.cmake)
endif ()
if (TARGET xbox_package OR TARGET xbox360_package OR TARGET zeebo_package)
  include (${CMAKE_SOURCE_DIR}/ports/shared/cmake/InstallGuide.cmake)
endif ()
include (${CMAKE_SOURCE_DIR}/cmake/SmokeTests.cmake)

# Shared .dylibs that pull in libSDL3.a need the same @available stub as bgdi.
if (TARGET bennugd_osxcross_rt)
  foreach (_tgt
      bgdi bgdc bgdrtm
      sdlhandler video render key joy mouse wm scroll bgload
      mod_sound mod_map mod_wpad mod_wm mod_video mod_timers mod_time
      mod_flic mod_debug)
    if (TARGET ${_tgt})
      target_link_libraries (${_tgt} bennugd_osxcross_rt)
    endif ()
  endforeach ()
endif ()
