cmake_minimum_required (VERSION 3.19)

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

  # Package presets declare both paths directly, including when they inherit.
  foreach (_field IN ITEMS binaryDir installDir)
    string (JSON _type ERROR_VARIABLE _error TYPE "${_configure}" "${_index}" "${_field}")
    if (NOT _type STREQUAL "STRING")
      message (FATAL_ERROR "${preset}: set ${_field} to a directory under the checkout")
    endif ()
    string (JSON _path GET "${_configure}" "${_index}" "${_field}")
    string (REGEX REPLACE [[^\$\{sourceDir\}/]] "" _path "${_path}")
    get_filename_component (_absolute "${_source}/${_path}" ABSOLUTE)
    if (IS_ABSOLUTE "${_path}" OR _absolute STREQUAL _source
        OR _path MATCHES [[(^|[/\\])\.\.([/\\]|$)|\$]] OR _path MATCHES "[\r\n]")
      message (FATAL_ERROR "${preset}: set ${_field} to a directory under the checkout")
    endif ()
    file (RELATIVE_PATH _${_field} "${_source}" "${_absolute}")
  endforeach ()
  set ("${build_dir}" "${_binaryDir}" PARENT_SCOPE)
  set ("${install_dir}" "${_installDir}" PARENT_SCOPE)
endfunction ()

# Direct invocation prints the paths for callers that already know the preset.
if (CMAKE_SCRIPT_MODE_FILE STREQUAL CMAKE_CURRENT_LIST_FILE)
  if (NOT DEFINED PRESET OR PRESET STREQUAL "")
    message (FATAL_ERROR "Set PRESET to a configure preset name")
  endif ()
  preset_paths ("${PRESET}" _build _install)
  execute_process (
    COMMAND "${CMAKE_COMMAND}" -E echo "${_build}\n${_install}"
    COMMAND_ERROR_IS_FATAL ANY
  )
endif ()
