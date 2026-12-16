set (_command "${ISO_TOOL}")
if (ISO_XORRISO)
  list (APPEND _command -as mkisofs)
endif ()

set (_temporary "${ISO_OUTPUT}.tmp")
set (_options -o "${_temporary}" -iso-level 1 -sysid PLAYSTATION -V BENNUGD64 -A BennuGD64)
file (REMOVE "${_temporary}")
execute_process (
  COMMAND ${_command} ${_options} -xa "${ISO_ROOT}"
  RESULT_VARIABLE _result
)
if (NOT _result STREQUAL "0")
  # Some ISO writers lack the XA option. Retry with the same ISO 9660 layout.
  file (REMOVE "${_temporary}")
  execute_process (
    COMMAND ${_command} ${_options} "${ISO_ROOT}"
    RESULT_VARIABLE _result
  )
endif ()
if (NOT _result STREQUAL "0")
  file (REMOVE "${_temporary}")
  message (FATAL_ERROR "Could not create ${ISO_OUTPUT}: ${_result}")
endif ()
file (RENAME "${_temporary}" "${ISO_OUTPUT}")
