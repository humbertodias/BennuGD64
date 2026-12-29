cmake_minimum_required (VERSION 3.19)

include ("${CMAKE_CURRENT_LIST_DIR}/PresetPaths.cmake")

# Docker builds put each preset's binaryDir under this folder (BENNUGD_BUILD_PREFIX in
# CMakePresets.json), apart from the native build of the same preset.
set (BENNUGD_DOCKER_BUILD_PREFIX "build-docker/")
# A native game (BENNUGD_NATIVE_PRG, doc/native.md) builds in trees of its own, so the
# preset's usual build and its package in dist/ stay as they are.
if (NOT "$ENV{BENNUGD_NATIVE_PRG}" STREQUAL "")
  set (BENNUGD_DOCKER_BUILD_PREFIX "build-docker/native/")
endif ()

# Describe how the Docker launcher builds a configure preset. Call load_preset_index first.
# A port name alone selects <port>-package. Sets PRESET, PLATFORM (the port whose image
# builds it), BUILD_DIR, INSTALL_DIR, LIBRETRO, APPLE_VARIANT and NATIVE_APPLE_SIM.
function (resolve_build_config name)
  find_configure_preset ("${name}" _preset)
  if (_preset STREQUAL "")
    find_configure_preset ("${name}-package" _preset)
    if (_preset STREQUAL "")
      message (FATAL_ERROR "Unknown configure preset or port '${name}'. Run cmake --list-presets.")
    endif ()
    set (name "${name}-package")
  endif ()

  if (name MATCHES "^(static|shared|libretro)$")
    set (_platform linux)
  else ()
    string (REGEX REPLACE "-.*$" "" _platform "${name}")
  endif ()
  get_filename_component (_source "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../.." ABSOLUTE)
  if (NOT EXISTS "${_source}/ports/${_platform}/Dockerfile")
    message (FATAL_ERROR "${name}: no Docker image builds this preset. Use cmake --preset ${name}.")
  endif ()

  set (_libretro 0)
  if (name MATCHES "libretro$")
    set (_libretro 1)
  endif ()
  set (_apple_variant device)
  if (name MATCHES "-simulator(-|$)")
    set (_apple_variant simulator)
  endif ()
  # The Xcode presets run on the macOS host; every other preset runs in Docker.
  set (_native 0)
  if (name MATCHES "^(ios|tvos)-simulator(-package)?$")
    if (NOT CMAKE_HOST_SYSTEM_NAME STREQUAL "Darwin")
      message (FATAL_ERROR "${name} needs Xcode. Use ${_platform}-simulator-cross-package instead.")
    endif ()
    set (_native 1)
  endif ()

  # Docker builds use their own build trees, so a native build of the same preset never
  # finds a cache that points at /src. The container gets the same prefix.
  if (_native)
    unset (ENV{BENNUGD_BUILD_PREFIX})
  else ()
    set (ENV{BENNUGD_BUILD_PREFIX} "${BENNUGD_DOCKER_BUILD_PREFIX}")
  endif ()
  preset_paths ("${name}" _build_dir _install_dir)
  set (PRESET "${name}" PARENT_SCOPE)
  set (PLATFORM "${_platform}" PARENT_SCOPE)
  set (BUILD_DIR "${_build_dir}" PARENT_SCOPE)
  set (INSTALL_DIR "${_install_dir}" PARENT_SCOPE)
  set (LIBRETRO "${_libretro}" PARENT_SCOPE)
  set (APPLE_VARIANT "${_apple_variant}" PARENT_SCOPE)
  set (NATIVE_APPLE_SIM "${_native}" PARENT_SCOPE)
endfunction ()
