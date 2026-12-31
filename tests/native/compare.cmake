# cmake -P: runs a DCB with bgdi and the same program built native, and fails
# if their standard output or exit code differ, or if a line of it starts with
# FAIL: a program's own checks, which bgdi and the native game could both fail.
#   -DBGDI=<bgdi> -DDCB=<program.dcb> -DNATIVE=<native game>

foreach (_var BGDI DCB NATIVE)
  if (NOT ${_var})
    message (FATAL_ERROR "compare.cmake: ${_var} is not set")
  endif ()
endforeach ()

get_filename_component (_dir "${DCB}" DIRECTORY)
execute_process (COMMAND "${BGDI}" "${DCB}" WORKING_DIRECTORY "${_dir}"
  RESULT_VARIABLE _bgdi_result OUTPUT_VARIABLE _bgdi_out ERROR_VARIABLE _bgdi_err)
# The native game holds its DCB: run it where there is no DCB to find.
set (_empty "${_dir}/native-run")
file (REMOVE_RECURSE "${_empty}")
file (MAKE_DIRECTORY "${_empty}")
execute_process (COMMAND "${NATIVE}" WORKING_DIRECTORY "${_empty}"
  RESULT_VARIABLE _native_result OUTPUT_VARIABLE _native_out ERROR_VARIABLE _native_err)

if (_bgdi_out STREQUAL "")
  message (FATAL_ERROR "bgdi printed nothing (exit ${_bgdi_result}):\n${_bgdi_err}")
endif ()
if (_native_err MATCHES "native processes do not match")
  message (FATAL_ERROR "The native code did not match the DCB:\n${_native_err}")
endif ()
if (NOT _bgdi_out STREQUAL _native_out OR NOT _bgdi_result STREQUAL _native_result)
  message (FATAL_ERROR "Output differs.\n--- bgdi (exit ${_bgdi_result})\n${_bgdi_out}\n--- native (exit ${_native_result})\n${_native_out}\n--- native stderr\n${_native_err}")
endif ()
if (_bgdi_out MATCHES "(^|\n)FAIL")
  message (FATAL_ERROR "The program's checks failed:\n${_bgdi_out}")
endif ()
string (REGEX MATCHALL "\n" _lines "${_bgdi_out}")
list (LENGTH _lines _count)
message (STATUS "Same output (${_count} lines, exit ${_bgdi_result})")
