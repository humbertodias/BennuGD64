cmake_minimum_required (VERSION 3.19)

# Print the checkout-relative binaryDir and installDir on stdout.
if (NOT DEFINED PRESET OR PRESET STREQUAL "")
  message (FATAL_ERROR "Set PRESET to a configure preset name")
endif ()

get_filename_component (_source "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
file (READ "${_source}/CMakePresets.json" _presets)
string (JSON _configure GET "${_presets}" configurePresets)
string (JSON _count LENGTH "${_configure}")

set (_index 0)
while (_index LESS _count)
  string (JSON _name GET "${_configure}" "${_index}" name)
  if (_name STREQUAL PRESET)
    break ()
  endif ()
  math (EXPR _index "${_index} + 1")
endwhile ()
if (_index EQUAL _count)
  message (FATAL_ERROR "Unknown configure preset: ${PRESET}")
endif ()

# Package presets declare both paths directly, including when they inherit.
foreach (_field IN ITEMS binaryDir installDir)
  string (JSON _type ERROR_VARIABLE _error TYPE "${_configure}" "${_index}" "${_field}")
  if (NOT _type STREQUAL "STRING")
    message (FATAL_ERROR "${PRESET}: set ${_field} to a directory under the checkout")
  endif ()
  string (JSON _path GET "${_configure}" "${_index}" "${_field}")
  string (REGEX REPLACE [[^\$\{sourceDir\}/]] "" _path "${_path}")
  get_filename_component (_absolute "${_source}/${_path}" ABSOLUTE)
  if (IS_ABSOLUTE "${_path}" OR _absolute STREQUAL _source
      OR _path MATCHES [[(^|[/\\])\.\.([/\\]|$)|\$]] OR _path MATCHES "[\r\n]")
    message (FATAL_ERROR "${PRESET}: set ${_field} to a directory under the checkout")
  endif ()
  file (RELATIVE_PATH _${_field} "${_source}" "${_absolute}")
endforeach ()

execute_process (
  COMMAND "${CMAKE_COMMAND}" -E echo "${_binaryDir}\n${_installDir}"
  COMMAND_ERROR_IS_FATAL ANY
)
