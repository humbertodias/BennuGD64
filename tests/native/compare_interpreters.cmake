# cmake -P: runs every program of tests/native with two interpreters and fails if
# any prints something else or exits with another code. For a change to the
# runtime or a move into bgdcore (doc/native.md): build bgdi before the change,
# keep it, and compare it with the bgdi after it.
#   cmake -DBGDC=<bgdc> -DOLD=<bgdi before> -DNEW=<bgdi after> [-DWORK=<dir>]
#         [-DSHARED=ON] -P tests/native/compare_interpreters.cmake
# <name>.txt next to a program is embedded in its DCB, as tests/native does.
# SHARED=ON adds tests/native/shared, programs that need modules only shared
# builds have (mod_mathi): then OLD and NEW must be installed shared builds,
# which find their modules next to them.

foreach (_var BGDC OLD NEW)
  if (NOT ${_var})
    message (FATAL_ERROR "compare_interpreters.cmake: ${_var} is not set")
  endif ()
  get_filename_component (${_var} "${${_var}}" ABSOLUTE)
endforeach ()
if (NOT WORK)
  set (WORK "${CMAKE_CURRENT_BINARY_DIR}/compare-interpreters")
endif ()
get_filename_component (WORK "${WORK}" ABSOLUTE)
file (MAKE_DIRECTORY "${WORK}")

file (GLOB _programs "${CMAKE_CURRENT_LIST_DIR}/*.prg")
if (SHARED)
  file (GLOB _shared_programs "${CMAKE_CURRENT_LIST_DIR}/shared/*.prg")
  list (APPEND _programs ${_shared_programs})
endif ()
set (_failed)
foreach (_prg IN LISTS _programs)
  get_filename_component (_name "${_prg}" NAME_WE)
  get_filename_component (_prg_dir "${_prg}" DIRECTORY)
  set (_files)
  if (EXISTS "${_prg_dir}/${_name}.txt")
    set (_files -f "${_name}.txt")
  endif ()
  set (_dcb "${WORK}/${_name}.dcb")
  execute_process (COMMAND "${BGDC}" -o "${_dcb}" "${_name}.prg" ${_files}
    WORKING_DIRECTORY "${_prg_dir}" RESULT_VARIABLE _result OUTPUT_VARIABLE _out ERROR_VARIABLE _out)
  if (NOT _result EQUAL 0)
    message (FATAL_ERROR "bgdc failed on ${_name}.prg:\n${_out}")
  endif ()
  # In WORK, where the program's files are not: they must come from the DCB.
  execute_process (COMMAND "${OLD}" "${_dcb}" WORKING_DIRECTORY "${WORK}"
    RESULT_VARIABLE _old_result OUTPUT_VARIABLE _old_out ERROR_QUIET)
  execute_process (COMMAND "${NEW}" "${_dcb}" WORKING_DIRECTORY "${WORK}"
    RESULT_VARIABLE _new_result OUTPUT_VARIABLE _new_out ERROR_QUIET)
  string (REGEX MATCHALL "\n" _lines "${_new_out}")
  list (LENGTH _lines _count)
  if (_old_out STREQUAL "")
    message (STATUS "${_name}: the old interpreter printed nothing (exit ${_old_result})")
    list (APPEND _failed "${_name}")
  elseif (NOT _old_out STREQUAL _new_out OR NOT _old_result STREQUAL _new_result)
    message (STATUS "${_name}: DIFFERS\n--- old (exit ${_old_result})\n${_old_out}\n--- new (exit ${_new_result})\n${_new_out}")
    list (APPEND _failed "${_name}")
  else ()
    message (STATUS "${_name}: same (${_count} lines, exit ${_new_result})")
  endif ()
endforeach ()
if (_failed)
  message (FATAL_ERROR "Different or empty: ${_failed}")
endif ()
