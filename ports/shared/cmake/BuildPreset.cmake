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
# A native game installs in its build tree, not in the preset's dist/ folder.
if (NOT "$ENV{BENNUGD_NATIVE_PRG}" STREQUAL "")
  set (_install_dir "${_build_dir}/package")
endif ()

set (_options)
# Pinned versions come from versions.env inside the configure; pass only per-build settings.
foreach (_name IN ITEMS BENNUGD_VERSION BENNUGD_BUNDLE_NAME BENNUGD_BUNDLE_IDENTIFIER)
  if (NOT "$ENV{${_name}}" STREQUAL "")
    list (APPEND _options "-D${_name}=$ENV{${_name}}")
  endif ()
endforeach ()
# A native game (doc/native.md) and its package's title, name and ID, always
# passed: unset, they clear the cache of a build that had them, so that build
# packages bgdi again.
foreach (_name IN ITEMS BENNUGD_NATIVE_PRG BENNUGD_NATIVE_FILES BENNUGD_NATIVE_STANDALONE BENNUGD_PACKAGE_TITLE
    BENNUGD_PACKAGE_NAME BENNUGD_PACKAGE_ID BENNUGD_PACKAGE_ICONS)
  list (APPEND _options "-D${_name}=$ENV{${_name}}")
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
# A native game's package (<build>/package, its tree's own) starts empty, so a
# file an earlier build installed, such as a main.dcb, does not stay in it.
if (NOT "$ENV{BENNUGD_NATIVE_PRG}" STREQUAL "")
  file (REMOVE_RECURSE "${_install_dir}")
endif ()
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
