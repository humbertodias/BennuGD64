# CMakePresets.json version 3 needs 3.21; find_* REQUIRED already needed 3.18.
cmake_minimum_required (VERSION 3.21)

# Pinned versions come only from versions.env (BENNUGD_PIN_<NAME>).
include (${CMAKE_CURRENT_LIST_DIR}/ports/shared/cmake/Versions.cmake)
bennugd_read_pins ()
set_property (DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${BENNUGD_VERSIONS_ENV}")

# Xcode simulator presets set CMAKE_SYSTEM_NAME; the osxcross toolchains read the same pins.
if (CMAKE_SYSTEM_NAME STREQUAL "iOS" AND NOT CMAKE_OSX_DEPLOYMENT_TARGET)
  set (CMAKE_OSX_DEPLOYMENT_TARGET "${BENNUGD_PIN_IOS_DEPLOYMENT_TARGET}" CACHE STRING "Minimum iOS version")
elseif (CMAKE_SYSTEM_NAME STREQUAL "tvOS" AND NOT CMAKE_OSX_DEPLOYMENT_TARGET)
  set (CMAKE_OSX_DEPLOYMENT_TARGET "${BENNUGD_PIN_TVOS_DEPLOYMENT_TARGET}" CACHE STRING "Minimum tvOS version")
endif ()

# Before project(): the NDK toolchain reads the API level from ANDROID_PLATFORM.
if (CMAKE_TOOLCHAIN_FILE MATCHES "android\\.toolchain\\.cmake$" AND NOT ANDROID_PLATFORM)
  set (ANDROID_PLATFORM "android-${BENNUGD_PIN_ANDROID_API}" CACHE STRING "Android API level")
endif ()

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
option (BENNUGD_BUNDLE_DEPS "Download and build zlib, libpng, SDL3 and SDL3_mixer via CMake FetchContent" ON)

include ("${CMAKE_CURRENT_LIST_DIR}/cmake/TargetPlatform.cmake")
if (NOT BENNUGD_TARGET_PLATFORM MATCHES "^(linux|macos|windows|wasi)$")
  include ("${CMAKE_CURRENT_LIST_DIR}/ports/${BENNUGD_TARGET_PLATFORM}/cmake/platform.cmake")
endif ()

if (BENNUGD_TARGET_PLATFORM STREQUAL "switch")
  option (BENNUGD_SWITCH_PACKAGE "Build and install a Switch NRO with demo games" OFF)
elseif (BENNUGD_TARGET_PLATFORM STREQUAL "dreamcast")
  option (BENNUGD_DREAMCAST_PACKAGE "Build and install a Dreamcast CDI with demo games" OFF)
elseif (BENNUGD_TARGET_PLATFORM STREQUAL "psp")
  option (BENNUGD_PSP_PACKAGE "Build and install a PSP EBOOT.PBP with demo games" OFF)
elseif (BENNUGD_TARGET_PLATFORM STREQUAL "vita")
  option (BENNUGD_VITA_PACKAGE "Build and install a Vita VPK with the bundled demo" OFF)
elseif (BENNUGD_TARGET_PLATFORM STREQUAL "ps2")
  option (BENNUGD_PS2_PACKAGE "Build and install a bootable PS2 ISO" OFF)
elseif (BENNUGD_TARGET_PLATFORM STREQUAL "ps3")
  option (BENNUGD_PS3_PACKAGE "Build and install a PS3 PKG with demo games" OFF)
elseif (BENNUGD_TARGET_PLATFORM STREQUAL "ps4")
  option (BENNUGD_PS4_PACKAGE "Build and install a PS4 PKG with demo games" OFF)
elseif (BENNUGD_TARGET_PLATFORM STREQUAL "wii")
  option (BENNUGD_WII_PACKAGE "Build and install a Wii homebrew package" OFF)
endif ()
if (CMAKE_SYSTEM_NAME MATCHES "WASI" OR CMAKE_C_COMPILER_TARGET MATCHES "wasm32-wasi")
  include (${CMAKE_SOURCE_DIR}/ports/wasi/cmake/platform.cmake)
endif ()
option (BENNUGD_LIBRETRO "Build the libretro core (bennugd_libretro) instead of a standalone bgdi" OFF)
if (BENNUGD_LIBRETRO)
  include (${CMAKE_SOURCE_DIR}/ports/libretro/cmake/platform.cmake)
endif ()
option (BENNUGD_STATIC_DEPS "Prefer statically linked third-party libraries" OFF)
set (BENNUGD_VERSION "" CACHE STRING "Release version (empty = git tag such as 1.2.3, else git describe)")

# gcw0 / embedded default remains static modules.
if (STATIC_MODULES)
  add_compile_definitions (__STATIC__)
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
  add_compile_definitions (NO_SOUND)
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

# TARGET_<suffix> for each port (TARGET_DC, TARGET_EMSCRIPTEN, TARGET_PS4, ...).
if (BENNUGD_TARGET_PLATFORM MATCHES "^(linux|macos|windows)$")
  if (CMAKE_SYSTEM_NAME MATCHES "Linux")
    add_compile_definitions (TARGET_LINUX)
  endif ()
else ()
  string (TOUPPER "${BENNUGD_PLATFORM_SUFFIX}" _target_define)
  add_compile_definitions ("TARGET_${_target_define}")
endif ()

if (CMAKE_SYSTEM_NAME MATCHES "Darwin")
  add_compile_definitions (TARGET_MAC)
endif ()

if (BENNUGD_PLATFORM_WINDOWS)
  add_compile_definitions (TARGET_WIN32 _CRT_SECURE_NO_WARNINGS _USE_MATH_DEFINES)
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
if (BENNUGD_PLATFORM_PS3)
  bennugd_ps3_engine_zlib_includes ()
endif ()

if (USE_LIBDES)
  add_compile_definitions (USE_LIBDES)
  include_directories (${CMAKE_SOURCE_DIR}/3rdparty/des-4.04b)
else ()
  find_package(OpenSSL REQUIRED)
  add_compile_definitions (USE_OPENSSL)
endif ()

# Temporary: map many SDL2 symbol names while structural API breaks are fixed.
if (NOT COMPILER_ONLY)
  add_compile_definitions (SDL_ENABLE_OLD_NAMES)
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
# The title a port's package shows (scripts/native.cmake gives a native game's).
set (BENNUGD_PACKAGE_TITLE "" CACHE STRING "Title of the port packages; empty is BennuGD64")
set (BENNUGD_TITLE "${BENNUGD_PACKAGE_TITLE}")
if (BENNUGD_TITLE STREQUAL "")
  set (BENNUGD_TITLE BennuGD64)
endif ()
# The packages' file name, and the five digits of their title IDs (PS3 BGD3xxxxx,
# PS4 BGDGxxxxx, Vita BGDVxxxxx, Android org.bennugd.gamexxxxx): two games with
# different IDs install side by side. 00001 is BennuGD64's own.
set (BENNUGD_PACKAGE_NAME "" CACHE STRING "File name of the port packages, without extension; empty is bennugd64")
set (BENNUGD_PACKAGE_ID "" CACHE STRING "Five digits for the port packages' title IDs; empty is 00001")
set (BENNUGD_PKG_NAME "${BENNUGD_PACKAGE_NAME}")
if (BENNUGD_PKG_NAME STREQUAL "")
  set (BENNUGD_PKG_NAME bennugd64)
elseif (NOT BENNUGD_PKG_NAME MATCHES "^[a-z0-9][a-z0-9_-]*$")
  message (FATAL_ERROR "BENNUGD_PACKAGE_NAME '${BENNUGD_PKG_NAME}': use lower-case letters, digits, '-' and '_'")
endif ()
# A folder made by scripts/package-icons.py: each port takes its icon from it.
set (BENNUGD_PACKAGE_ICONS "" CACHE PATH "Folder of the port packages' icons (scripts/package-icons.py); empty keeps BennuGD64's")
# bennugd_package_icon (<file> <var>): the icon's path in that folder, or empty.
function (bennugd_package_icon file var)
  set (_path "")
  if (NOT BENNUGD_PACKAGE_ICONS STREQUAL "" AND EXISTS "${BENNUGD_PACKAGE_ICONS}/${file}")
    set (_path "${BENNUGD_PACKAGE_ICONS}/${file}")
  endif ()
  set ("${var}" "${_path}" PARENT_SCOPE)
endfunction ()
set (BENNUGD_PKG_ID "${BENNUGD_PACKAGE_ID}")
if (BENNUGD_PKG_ID STREQUAL "")
  set (BENNUGD_PKG_ID 00001)
elseif (NOT BENNUGD_PKG_ID MATCHES "^[0-9][0-9][0-9][0-9][0-9]$")
  message (FATAL_ERROR "BENNUGD_PACKAGE_ID '${BENNUGD_PKG_ID}': give five digits")
endif ()
# The title for XML files (Wii meta.xml, Pandora PXML.xml).
string (REPLACE "&" "&amp;" BENNUGD_TITLE_XML "${BENNUGD_TITLE}")
string (REPLACE "<" "&lt;" BENNUGD_TITLE_XML "${BENNUGD_TITLE_XML}")
string (REPLACE ">" "&gt;" BENNUGD_TITLE_XML "${BENNUGD_TITLE_XML}")
# Consoles read and write in a folder named after the package (bgd_platform.h).
if (BENNUGD_CONSOLE)
  add_compile_definitions ("BGD_PACKAGE_DIR=\"${BENNUGD_PKG_NAME}\"")
endif ()

if (USE_LIBDES)
  add_subdirectory (3rdparty)
endif ()
# IDE integrations are opt-in at runtime. Other ports keep the original VM.
set (_bgdi_debug OFF)
set (_bgdi_embed OFF)
if (STATIC_MODULES AND NOT COMPILER_ONLY AND NOT BENNUGD_LIBRETRO)
  if (BENNUGD_TARGET_PLATFORM MATCHES "^(macos|linux|windows)$")
    set (_bgdi_embed ON)
    set (_bgdi_debug ON)
  elseif (EMSCRIPTEN)
    set (_bgdi_debug ON)
  endif ()
endif ()
option (BENNUGD_ENABLE_DEBUGGER "Build bgdi-debug with the --debug protocol" ${_bgdi_debug})
option (BENNUGD_ENABLE_EMBEDDED_PLAYER "Build bgdi-debug with --embedded shared video and input" ${_bgdi_embed})
# The IDE integrations go only into bgdi-debug; bgdi runs games without their overhead.
set (BENNUGD_IDE_DEFINITIONS)
if (BENNUGD_ENABLE_DEBUGGER AND _bgdi_debug)
  list (APPEND BENNUGD_IDE_DEFINITIONS BGD_IDE_DEBUGGER)
endif ()
if (BENNUGD_ENABLE_EMBEDDED_PLAYER AND _bgdi_embed)
  list (APPEND BENNUGD_IDE_DEFINITIONS BGD_EMBEDDED_PLAYER)
endif ()
include (${CMAKE_SOURCE_DIR}/cmake/IdeVariant.cmake)
include (${CMAKE_SOURCE_DIR}/cmake/BennuModule.cmake)
include_directories ("${CMAKE_CURRENT_SOURCE_DIR}/core")
if (NOT COMPILER_ONLY)
  # Before the modules, which are glue over it (doc/native.md).
  add_subdirectory (core/bgdcore)
  add_subdirectory (modules)
endif ()
string (TOUPPER "${BENNUGD_TARGET_PLATFORM}" _package_platform)
if (BENNUGD_${_package_platform}_PACKAGE AND NOT BENNUGD_LIBRETRO
    AND BENNUGD_TARGET_PLATFORM MATCHES "^(wasm|zeebo)$")
  include ("${CMAKE_SOURCE_DIR}/ports/${BENNUGD_TARGET_PLATFORM}/cmake/prepare-package.cmake")
endif ()
add_subdirectory (core)
if (BENNUGD_LIBRETRO)
  add_subdirectory (ports/libretro/src)
endif ()
set (_port_package_platforms
  android dreamcast pandora ps2 ps3 ps4 ps5 psp switch vita wasm wii xbox xbox360 zeebo
)
if (BENNUGD_TARGET_PLATFORM IN_LIST _port_package_platforms
    AND BENNUGD_${_package_platform}_PACKAGE AND NOT BENNUGD_LIBRETRO AND TARGET bgdi)
  include ("${CMAKE_SOURCE_DIR}/ports/${BENNUGD_TARGET_PLATFORM}/cmake/package.cmake")
endif ()
if (TARGET bgdi-debug AND TARGET bgdc AND _bgdi_embed AND BENNUGD_ENABLE_DEBUGGER)
  option (BENNUGD_BUILD_DAP "Build the desktop Debug Adapter Protocol server" ON)
  if (BENNUGD_BUILD_DAP)
    add_subdirectory (tools/bgdi-dap dap)
  endif ()
endif ()
# The language server needs only bgdc, plus SDL to start it.
if (TARGET bgdc AND TARGET ${BENNUGD_SDL3_TARGET} AND NOT BENNUGD_LIBRETRO
    AND BENNUGD_TARGET_PLATFORM MATCHES "^(macos|linux|windows)$")
  option (BENNUGD_BUILD_LSP "Build the Language Server Protocol server" ON)
  if (BENNUGD_BUILD_LSP)
    add_subdirectory (tools/bgdc-lsp lsp)
  endif ()
endif ()
# The BennuGD printer (doc/bgdp.md): desktop, beside bgdc.
if (TARGET bgdc AND NOT BENNUGD_LIBRETRO AND BENNUGD_TARGET_PLATFORM MATCHES "^(macos|linux|windows)$")
  add_subdirectory (tools/bgdp)
endif ()
include (${CMAKE_SOURCE_DIR}/cmake/InstallLayout.cmake)
if (BENNUGD_TARGET_PLATFORM MATCHES "^(ios|tvos)$"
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
      bgdi-dap bgdc-lsp bgdi bgdi-debug bgdc bgdrtm
      sdlhandler video render key joy mouse wm scroll bgload
      mod_sound mod_map mod_wpad mod_wm mod_video mod_timers mod_time
      mod_flic mod_debug)
    if (TARGET ${_tgt})
      target_link_libraries (${_tgt} bennugd_osxcross_rt)
    endif ()
  endforeach ()
endif ()
