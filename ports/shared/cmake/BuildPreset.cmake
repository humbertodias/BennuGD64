cmake_minimum_required (VERSION 3.19)

include ("${CMAKE_CURRENT_LIST_DIR}/PresetPaths.cmake")

# Resolve the paths in the checkout where the build actually runs.
get_filename_component (_source "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
if (NOT DEFINED PRESET OR PRESET STREQUAL "")
  message (FATAL_ERROR "Set PRESET to a configure preset name")
endif ()
preset_paths ("${PRESET}" _build_dir _install_dir)
set (_build_dir "${_source}/${_build_dir}")
set (_install_dir "${_source}/${_install_dir}")

set (_options)
foreach (_pair IN ITEMS
    BENNUGD_VERSION:BENNUGD_VERSION BENNUGD_ZLIB_VERSION:ZLIB_VERSION BENNUGD_LIBPNG_VERSION:LIBPNG_VERSION
    BENNUGD_SDL3_REF:SDL3_REF BENNUGD_SDL3_MIXER_REF:SDL3_MIXER_REF
    BENNUGD_SDL3_SWITCH_REF:SDL3_SWITCH_REF BENNUGD_SDL3_WII_REF:SDL3_WII_REF
    BENNUGD_SDL3_DREAMCAST_REF:SDL3_DREAMCAST_REF BENNUGD_SDL3_PS3_REF:SDL3_PS3_REF
    BENNUGD_WASI_SDK_VERSION:WASI_SDK_VERSION BENNUGD_WASI_SDK_VERSION_FULL:WASI_SDK_VERSION_FULL
    BENNUGD_BUNDLE_NAME:BENNUGD_BUNDLE_NAME BENNUGD_BUNDLE_IDENTIFIER:BENNUGD_BUNDLE_IDENTIFIER)
  string (REPLACE ":" ";" _pair "${_pair}")
  list (GET _pair 0 _cache)
  list (GET _pair 1 _environment)
  if (NOT "$ENV{${_environment}}" STREQUAL "")
    list (APPEND _options "-D${_cache}=$ENV{${_environment}}")
  endif ()
endforeach ()

# FetchContent sub-builds retain absolute paths. CI can restore _deps on its own.
if (EXISTS "${_build_dir}/CMakeCache.txt")
  file (STRINGS "${_build_dir}/CMakeCache.txt" _home REGEX "^CMAKE_HOME_DIRECTORY:INTERNAL=")
endif ()
if (NOT "${_home}" STREQUAL "CMAKE_HOME_DIRECTORY:INTERNAL=${_source}")
  foreach (_tree IN ITEMS "${_build_dir}" "${_build_dir}/host" "${_build_dir}/native" "${_build_dir}/wasi")
    file (REMOVE "${_tree}/CMakeCache.txt")
    file (GLOB _stale_deps "${_tree}/_deps/*-subbuild" "${_tree}/_deps/*-build" "${_tree}/_deps/*-tmp")
    file (REMOVE_RECURSE "${_tree}/CMakeFiles" ${_stale_deps})
  endforeach ()
endif ()

execute_process (
  COMMAND ${CONFIGURE_WRAPPER} "${CMAKE_COMMAND}" --preset "${PRESET}"
    -S "${_source}" -B "${_build_dir}" ${_options} ${CONFIGURE_OPTIONS}
  WORKING_DIRECTORY "${_source}" COMMAND_ERROR_IS_FATAL ANY
)
execute_process (COMMAND "${CMAKE_COMMAND}" --build --preset "${PRESET}"
  WORKING_DIRECTORY "${_source}" COMMAND_ERROR_IS_FATAL ANY)
set (_install_args --prefix "${_install_dir}")
if (DEFINED BUILD_CONFIG)
  list (APPEND _install_args --config "${BUILD_CONFIG}")
endif ()
execute_process (COMMAND "${CMAKE_COMMAND}" --install "${_build_dir}" ${_install_args}
  WORKING_DIRECTORY "${_source}" COMMAND_ERROR_IS_FATAL ANY)

if (RUN_TESTS)
  execute_process (COMMAND "${CMAKE_CTEST_COMMAND}" --preset "${PRESET}" --output-on-failure
    WORKING_DIRECTORY "${_source}" COMMAND_ERROR_IS_FATAL ANY)
endif ()
if (CODESIGN)
  execute_process (COMMAND bash "${_source}/ports/macos/scripts/codesign.sh" "${_install_dir}"
    WORKING_DIRECTORY "${_source}" COMMAND_ERROR_IS_FATAL ANY)
endif ()
