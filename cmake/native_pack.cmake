# cmake -P helper of bennugd_add_native_game (NativeGame.cmake): appends the
# program's DCB to the native runtime with bgdc -s and makes the result
# executable.
#   -DBGDC=<bgdc> -DRUNTIME=<name>-runtime -DPRG=<file.prg> -DOUT=<game>

foreach (_var BGDC RUNTIME PRG OUT)
  if (NOT ${_var})
    message (FATAL_ERROR "native_pack.cmake: ${_var} is not set")
  endif ()
endforeach ()

execute_process (
  COMMAND "${BGDC}" -s "${RUNTIME}" -o "${OUT}" "${PRG}"
  RESULT_VARIABLE _result
  OUTPUT_VARIABLE _output
  ERROR_VARIABLE _output
)
if (NOT _result EQUAL 0 OR NOT EXISTS "${OUT}")
  message (FATAL_ERROR "bgdc -s failed (${_result}):\n${_output}")
endif ()

file (CHMOD "${OUT}" PERMISSIONS
  OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE)
