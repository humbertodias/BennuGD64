cmake_minimum_required (VERSION 3.19)

function (preset_directory source preset field output)
  string (JSON _name GET "${preset}" name)
  string (JSON _type ERROR_VARIABLE _error TYPE "${preset}" "${field}")
  if (NOT _type STREQUAL "STRING")
    message (FATAL_ERROR "${_name}: set ${field} to a directory")
  endif ()
  string (JSON _path GET "${preset}" "${field}")

  # Package paths are mounted in Docker. Prefetch can copy from external caches.
  if ("CHECKOUT" IN_LIST ARGN)
    string (REGEX REPLACE [[^\$\{sourceDir\}/]] "" _relative "${_path}")
    get_filename_component (_absolute "${source}/${_relative}" ABSOLUTE)
    if (IS_ABSOLUTE "${_relative}" OR _absolute STREQUAL source
        OR _relative MATCHES [[(^|[/\\])\.\.([/\\]|$)|\$]] OR _relative MATCHES "[\r\n]")
      message (FATAL_ERROR "${_name}: set ${field} to a directory under the checkout")
    endif ()
  else ()
    string (REPLACE [[${sourceDir}]] "${source}" _expanded "${_path}")
    get_filename_component (_absolute "${_expanded}" ABSOLUTE BASE_DIR "${source}")
  endif ()
  set ("${output}" "${_absolute}" PARENT_SCOPE)
endfunction ()

function (preset_paths preset build_dir install_dir)
  get_filename_component (_source "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../.." ABSOLUTE)
  file (READ "${_source}/CMakePresets.json" _presets)
  string (JSON _configure GET "${_presets}" configurePresets)
  string (JSON _count LENGTH "${_configure}")

  set (_index 0)
  while (_index LESS _count)
    string (JSON _name GET "${_configure}" "${_index}" name)
    if (_name STREQUAL preset)
      break ()
    endif ()
    math (EXPR _index "${_index} + 1")
  endwhile ()
  if (_index EQUAL _count)
    message (FATAL_ERROR "Unknown configure preset: ${preset}")
  endif ()

  # Package presets need both paths. Cache lookups only request binaryDir.
  string (JSON _preset GET "${_configure}" "${_index}")
  preset_directory ("${_source}" "${_preset}" binaryDir _build CHECKOUT)
  preset_directory ("${_source}" "${_preset}" installDir _install CHECKOUT)
  file (RELATIVE_PATH _build "${_source}" "${_build}")
  file (RELATIVE_PATH _install "${_source}" "${_install}")
  set ("${build_dir}" "${_build}" PARENT_SCOPE)
  set ("${install_dir}" "${_install}" PARENT_SCOPE)
endfunction ()

# Direct invocation reports paths to GitHub Actions or prints them locally.
if (CMAKE_SCRIPT_MODE_FILE STREQUAL CMAKE_CURRENT_LIST_FILE)
  if (NOT DEFINED PRESET OR PRESET STREQUAL "")
    message (FATAL_ERROR "Set PRESET to a configure preset name")
  endif ()
  preset_paths ("${PRESET}" _build _install)
  if (NOT "$ENV{GITHUB_OUTPUT}" STREQUAL "")
    file (APPEND "$ENV{GITHUB_OUTPUT}" "build_dir=${_build}\ninstall_dir=${_install}\n")
  else ()
    execute_process (
      COMMAND "${CMAKE_COMMAND}" -E echo "${_build}\n${_install}"
      COMMAND_ERROR_IS_FATAL ANY
    )
  endif ()
endif ()
