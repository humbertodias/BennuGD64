# Download and build zlib, libpng, SDL3 and SDL3_mixer as static PIC libraries.
# Used when BENNUGD_BUNDLE_DEPS=ON so a single CMake configure/build is enough.

include (FetchContent)

if (POLICY CMP0135)
  cmake_policy (SET CMP0135 NEW)
endif ()

# Dependencies are declared with a SOURCE_SUBDIR that does not exist, so
# FetchContent_MakeAvailable only downloads them (the replacement for the
# deprecated FetchContent_Populate(<name>), CMP0169). This file then patches
# the sources where needed and calls add_subdirectory itself.
set (_bennugd_populate_only SOURCE_SUBDIR bennugd-populate-only)

set (BENNUGD_ZLIB_VERSION "${BENNUGD_PIN_ZLIB_VERSION}" CACHE STRING "zlib version to fetch")
set (BENNUGD_LIBPNG_VERSION "${BENNUGD_PIN_LIBPNG_VERSION}" CACHE STRING "libpng version to fetch")
set (BENNUGD_SDL3_REF "${BENNUGD_PIN_SDL3_REF}" CACHE STRING "SDL3 git tag/branch to fetch")
set (BENNUGD_SDL3_GIT_REPOSITORY "https://github.com/libsdl-org/SDL.git" CACHE STRING "SDL3 git repository")
set (BENNUGD_SDL3_SWITCH_REF "${BENNUGD_PIN_SDL3_SWITCH_REF}" CACHE STRING "devkitPro SDL3 Switch branch")
set (BENNUGD_SDL3_DREAMCAST_REF "${BENNUGD_PIN_SDL3_DREAMCAST_REF}" CACHE STRING "GPF SDL3 Dreamcast branch")
set (BENNUGD_SDL3_WII_REF "${BENNUGD_PIN_SDL3_WII_REF}" CACHE STRING "libogc2 SDL3 Wii branch")
set (BENNUGD_SDL3_PS3_REF "${BENNUGD_PIN_SDL3_PS3_REF}" CACHE STRING "onesixromcom SDL3 PS3 branch")
set (BENNUGD_SDL3_MIXER_REF "${BENNUGD_PIN_SDL3_MIXER_REF}" CACHE STRING "SDL3_mixer git tag/branch to fetch")

# Static archives must be PIC so they can later link into .so/.dylib modules.
# Switch/Dreamcast/PSP/Vita/PS2/Pandora/Wii homebrew uses the toolchain PIE/KOS/pspdev/vitasdk/libogc flags instead.
if (NOT BENNUGD_CONSOLE AND NOT BENNUGD_TARGET_PLATFORM MATCHES "^(wasm|wasi|pandora)$")
  set (CMAKE_POSITION_INDEPENDENT_CODE ON)
  if (NOT MSVC)
    set (CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fPIC")
    set (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fPIC")
  endif ()
endif ()

set (_bennugd_saved_shared "${BUILD_SHARED_LIBS}")
set (BUILD_SHARED_LIBS OFF)

# Fetched deps are linked in-tree; do not generate their install/export rules.
# libpng's install(EXPORT) otherwise requires zlibstatic in an export set.
set (_bennugd_saved_skip_install "${CMAKE_SKIP_INSTALL_RULES}")
set (CMAKE_SKIP_INSTALL_RULES ON)
set (SKIP_INSTALL_ALL ON CACHE BOOL "" FORCE)
set (SKIP_INSTALL_EXPORT ON CACHE BOOL "" FORCE)
set (SKIP_INSTALL_LIBRARIES ON CACHE BOOL "" FORCE)
set (SKIP_INSTALL_HEADERS ON CACHE BOOL "" FORCE)
set (SKIP_INSTALL_FILES ON CACHE BOOL "" FORCE)

# --- zlib ---
# Prefer the selected zlib target when dependencies call find_package(ZLIB).
function (bennugd_write_find_zlib)
  set (_includes "")
  math (EXPR _last "${ARGC} - 1")
  foreach (_index RANGE "${_last}")
    string (REPLACE "\\" "\\\\" _dir "${ARGV${_index}}")
    string (REPLACE "\"" "\\\"" _dir "${_dir}")
    string (REPLACE "$" "\\$" _dir "${_dir}")
    string (APPEND _includes " \"${_dir}\"")
  endforeach ()
  set (_module_dir "${CMAKE_BINARY_DIR}/cmake-overrides")
  file (WRITE "${_module_dir}/FindZLIB.cmake"
"if (TARGET ZLIB::ZLIB)
  set (ZLIB_FOUND TRUE)
  set (ZLIB_INCLUDE_DIR${_includes})
  set (ZLIB_INCLUDE_DIRS${_includes})
  set (ZLIB_LIBRARIES ZLIB::ZLIB)
  set (ZLIB_LIBRARY ZLIB::ZLIB)
  return ()
endif ()
")
  list (PREPEND CMAKE_MODULE_PATH "${_module_dir}")
  set (CMAKE_MODULE_PATH "${CMAKE_MODULE_PATH}" PARENT_SCOPE)
endfunction ()

function (bennugd_import_sdk_zlib_png zlib_library zlib_include png_library png_includes)
  if (NOT TARGET ZLIB::ZLIB)
    add_library (ZLIB::ZLIB STATIC IMPORTED GLOBAL)
    set_target_properties (ZLIB::ZLIB PROPERTIES
      IMPORTED_LOCATION "${zlib_library}"
      INTERFACE_INCLUDE_DIRECTORIES "${zlib_include}"
    )
  endif ()
  if (NOT TARGET PNG::PNG)
    add_library (PNG::PNG STATIC IMPORTED GLOBAL)
    set_target_properties (PNG::PNG PROPERTIES
      IMPORTED_LOCATION "${png_library}"
      INTERFACE_INCLUDE_DIRECTORIES "${png_includes}"
      INTERFACE_LINK_LIBRARIES ZLIB::ZLIB
    )
  endif ()
  set (ZLIB_INCLUDE_DIRS "${zlib_include}" PARENT_SCOPE)
  set (ZLIB_FOUND TRUE PARENT_SCOPE)
  set (_bennugd_zlib_include_dirs "${zlib_include}" PARENT_SCOPE)
  set (_bennugd_skip_fetch_zlib_png TRUE PARENT_SCOPE)
endfunction ()

set (_bennugd_skip_fetch_zlib_png FALSE)

# Port specifics live in ports/<platform>/cmake/deps.cmake. Its top level runs here: it may
# take zlib and libpng from the SDK (bennugd_import_sdk_zlib_png) or point SDL3 at a fork.
# It may also redefine these macros, which run in this file's scope at each step:
#   bennugd_deps_png_options    before libpng is configured
#   bennugd_deps_sdl3_options   before SDL3 is configured
#   bennugd_deps_patch_sdl3     on a fresh SDL3 checkout (sdl3_SOURCE_DIR)
#   bennugd_deps_sdl3_target    after SDL3 is configured
#   bennugd_deps_patch_mixer    on a fresh SDL3_mixer checkout (sdl3_mixer_SOURCE_DIR)
#   bennugd_deps_mixer_target   after SDL3_mixer is configured
# A port that keeps its SDK's SDL3 sets BENNUGD_SDL3_FROM_SDK.
macro (bennugd_deps_png_options)
endmacro ()
macro (bennugd_deps_sdl3_options)
endmacro ()
macro (bennugd_deps_patch_sdl3)
endmacro ()
macro (bennugd_deps_sdl3_target)
endmacro ()
macro (bennugd_deps_patch_mixer)
endmacro ()
macro (bennugd_deps_mixer_target)
endmacro ()

include ("${CMAKE_SOURCE_DIR}/ports/${BENNUGD_TARGET_PLATFORM}/cmake/deps.cmake" OPTIONAL)

if (NOT _bennugd_skip_fetch_zlib_png)
set (ZLIB_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_Declare (
  zlib
  URL "https://github.com/madler/zlib/releases/download/v${BENNUGD_ZLIB_VERSION}/zlib-${BENNUGD_ZLIB_VERSION}.tar.gz"
  ${_bennugd_populate_only}
)
FetchContent_GetProperties (zlib)
if (NOT zlib_POPULATED)
  FetchContent_MakeAvailable (zlib)
endif ()
add_subdirectory (${zlib_SOURCE_DIR} ${zlib_BINARY_DIR} EXCLUDE_FROM_ALL)

if (NOT TARGET ZLIB::ZLIB)
  if (TARGET zlibstatic)
    add_library (ZLIB::ZLIB ALIAS zlibstatic)
  elseif (TARGET zlib)
    add_library (ZLIB::ZLIB ALIAS zlib)
  else ()
    message (FATAL_ERROR "Bundled zlib did not create zlibstatic or zlib")
  endif ()
endif ()
set (ZLIB_INCLUDE_DIR "${zlib_SOURCE_DIR};${zlib_BINARY_DIR}")
set (ZLIB_INCLUDE_DIRS "${zlib_SOURCE_DIR}" "${zlib_BINARY_DIR}")
set (_bennugd_zlib_include_dirs "${zlib_SOURCE_DIR}" "${zlib_BINARY_DIR}")
set (ZLIB_FOUND TRUE)

bennugd_write_find_zlib ("${zlib_SOURCE_DIR}" "${zlib_BINARY_DIR}")
endif ()

if (COMPILER_ONLY)
  set (BUILD_SHARED_LIBS "${_bennugd_saved_shared}")
  set (CMAKE_SKIP_INSTALL_RULES "${_bennugd_saved_skip_install}")
  return ()
endif ()

# --- libpng ---
if (NOT _bennugd_skip_fetch_zlib_png)
set (PNG_SHARED OFF CACHE BOOL "" FORCE)
set (PNG_STATIC ON CACHE BOOL "" FORCE)
set (PNG_FRAMEWORK OFF CACHE BOOL "" FORCE)
set (PNG_TESTS OFF CACHE BOOL "" FORCE)
set (PNG_TOOLS OFF CACHE BOOL "" FORCE)
bennugd_deps_png_options ()
FetchContent_Declare (
  libpng
  URL "https://github.com/pnggroup/libpng/archive/refs/tags/v${BENNUGD_LIBPNG_VERSION}.tar.gz"
  ${_bennugd_populate_only}
)
FetchContent_GetProperties (libpng)
if (NOT libpng_POPULATED)
  FetchContent_MakeAvailable (libpng)
  add_subdirectory (${libpng_SOURCE_DIR} ${libpng_BINARY_DIR} EXCLUDE_FROM_ALL)
endif ()

if (NOT TARGET PNG::PNG)
  if (TARGET png_static)
    add_library (PNG::PNG ALIAS png_static)
  elseif (TARGET png)
    add_library (PNG::PNG ALIAS png)
  else ()
    message (FATAL_ERROR "Bundled libpng did not create png_static or png")
  endif ()
endif ()
endif ()

# --- SDL3 ---
# SDLActivity loads libSDL3.so + libmain.so. Other targets link SDL statically.
if (ANDROID)
  set (SDL_SHARED ON CACHE BOOL "" FORCE)
  set (SDL_STATIC OFF CACHE BOOL "" FORCE)
else ()
  set (SDL_SHARED OFF CACHE BOOL "" FORCE)
  set (SDL_STATIC ON CACHE BOOL "" FORCE)
endif ()
set (SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set (SDL_TESTS OFF CACHE BOOL "" FORCE)
set (SDL_INSTALL_DOCS OFF CACHE BOOL "" FORCE)
set (SDL_LIBUSB OFF CACHE BOOL "" FORCE)
set (SDL_HIDAPI_LIBUSB OFF CACHE BOOL "" FORCE)
bennugd_deps_sdl3_options ()

if (BENNUGD_SDL3_FROM_SDK)
  find_package (SDL3 REQUIRED CONFIG)
else ()
FetchContent_Declare (
  sdl3
  GIT_REPOSITORY "${BENNUGD_SDL3_GIT_REPOSITORY}"
  GIT_TAG "${BENNUGD_SDL3_REF}"
  GIT_SHALLOW TRUE
  ${_bennugd_populate_only}
)
FetchContent_GetProperties (sdl3)
if (NOT sdl3_POPULATED)
  FetchContent_MakeAvailable (sdl3)
  bennugd_deps_patch_sdl3 ()
  add_subdirectory (${sdl3_SOURCE_DIR} ${sdl3_BINARY_DIR} EXCLUDE_FROM_ALL)
endif ()

bennugd_deps_sdl3_target ()

if (EXISTS "${sdl3_BINARY_DIR}/SDL3Config.cmake")
  set (SDL3_DIR "${sdl3_BINARY_DIR}" CACHE PATH "" FORCE)
elseif (EXISTS "${sdl3_BINARY_DIR}/cmake/SDL3Config.cmake")
  set (SDL3_DIR "${sdl3_BINARY_DIR}/cmake" CACHE PATH "" FORCE)
endif ()
list (PREPEND CMAKE_PREFIX_PATH "${sdl3_BINARY_DIR}")
endif ()

# --- SDL3_mixer ---
if (NOT NO_SOUND)
  set (SDLMIXER_DEPS_SHARED OFF CACHE BOOL "" FORCE)
  set (SDLMIXER_VENDORED ON CACHE BOOL "" FORCE)
  set (SDLMIXER_EXAMPLES OFF CACHE BOOL "" FORCE)
  set (SDLMIXER_TESTS OFF CACHE BOOL "" FORCE)
  set (SDLMIXER_STRICT OFF CACHE BOOL "" FORCE)
  set (SDLMIXER_GME OFF CACHE BOOL "" FORCE)
  set (SDLMIXER_MOD ON CACHE BOOL "" FORCE)
  set (SDLMIXER_MOD_XMP ON CACHE BOOL "" FORCE)
  set (SDLMIXER_MOD_XMP_SHARED OFF CACHE BOOL "" FORCE)
  set (SDLMIXER_MIDI OFF CACHE BOOL "" FORCE)
  set (SDLMIXER_WAVPACK OFF CACHE BOOL "" FORCE)
  set (SDLMIXER_FLAC OFF CACHE BOOL "" FORCE)
  set (SDLMIXER_OPUS OFF CACHE BOOL "" FORCE)
  set (SDLMIXER_MP3 ON CACHE BOOL "" FORCE)
  set (SDLMIXER_MP3_DRMP3 ON CACHE BOOL "" FORCE)
  set (SDLMIXER_MP3_MPG123 OFF CACHE BOOL "" FORCE)
  set (SDLMIXER_VORBIS_STB ON CACHE BOOL "" FORCE)
  set (SDLMIXER_VORBIS_VORBISFILE OFF CACHE BOOL "" FORCE)
  set (SDLMIXER_VORBIS_TREMOR OFF CACHE BOOL "" FORCE)
  FetchContent_Declare (
    sdl3_mixer
    GIT_REPOSITORY "https://github.com/libsdl-org/SDL_mixer.git"
    GIT_TAG "${BENNUGD_SDL3_MIXER_REF}"
    GIT_SHALLOW TRUE
    GIT_SUBMODULES ""
    GIT_SUBMODULES_RECURSE OFF
    ${_bennugd_populate_only}
  )
  FetchContent_GetProperties (sdl3_mixer)
  if (NOT sdl3_mixer_POPULATED)
    FetchContent_MakeAvailable (sdl3_mixer)
    # Use the libxmp revision pinned by the SDL3_mixer release (LIBXMP_REF in versions.env).
    # Populate the submodule path for both Git checkouts and source archives.
    FetchContent_Declare (
      libxmp
      URL "https://codeload.github.com/libsdl-org/libxmp/tar.gz/${BENNUGD_PIN_LIBXMP_REF}"
      URL_HASH "SHA256=${BENNUGD_PIN_LIBXMP_SHA256}"
      SOURCE_DIR "${sdl3_mixer_SOURCE_DIR}/external/libxmp"
      ${_bennugd_populate_only}
    )
    FetchContent_MakeAvailable (libxmp)
    if (MSVC)
      set (_stb "${sdl3_mixer_SOURCE_DIR}/src/decoder_stb_vorbis.c")
      if (EXISTS "${_stb}")
        file (READ "${_stb}" _stb_txt)
        string (REPLACE
          "#define STB_FORCEINLINE SDL_FORCE_INLINE"
          "#define STB_FORCEINLINE static SDL_FORCE_INLINE"
          _stb_txt "${_stb_txt}")
        file (WRITE "${_stb}" "${_stb_txt}")
      endif ()
    endif ()
    bennugd_deps_patch_mixer ()
    add_subdirectory (${sdl3_mixer_SOURCE_DIR} ${sdl3_mixer_BINARY_DIR} EXCLUDE_FROM_ALL)
  endif ()
  bennugd_deps_mixer_target ()
endif ()

# SDL's find_package(ZLIB) can clear ZLIB_INCLUDE_DIRS. Engine sources include
# zlib.h via files_st.h without linking ZLIB::ZLIB on every target.
if (DEFINED _bennugd_zlib_include_dirs)
  set (ZLIB_INCLUDE_DIRS "${_bennugd_zlib_include_dirs}")
  include_directories (${_bennugd_zlib_include_dirs})
  if (NOT TARGET bennugd_zlib_hdr)
    add_library (bennugd_zlib_hdr INTERFACE)
    target_include_directories (bennugd_zlib_hdr INTERFACE ${_bennugd_zlib_include_dirs})
  endif ()
endif ()

set (BUILD_SHARED_LIBS "${_bennugd_saved_shared}")
set (CMAKE_SKIP_INSTALL_RULES "${_bennugd_saved_skip_install}")

if (TARGET xmp_static)
  install (FILES "${sdl3_mixer_SOURCE_DIR}/external/libxmp/docs/COPYING"
    DESTINATION . RENAME LICENSE.libxmp.txt)
endif ()
