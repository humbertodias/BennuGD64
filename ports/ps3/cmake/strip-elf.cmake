if (STRIP_TOOL)
  execute_process (
    COMMAND "${STRIP_TOOL}" --strip-debug "${INPUT}" -o "${OUTPUT}"
    RESULT_VARIABLE _result
  )
  if (NOT _result STREQUAL "0")
    execute_process (
      COMMAND "${STRIP_TOOL}" "${INPUT}" -o "${OUTPUT}"
      RESULT_VARIABLE _result
    )
  endif ()
else ()
  execute_process (
    COMMAND "${CMAKE_COMMAND}" -E copy "${INPUT}" "${OUTPUT}"
    RESULT_VARIABLE _result
  )
endif ()
if (NOT _result STREQUAL "0")
  message (FATAL_ERROR "Could not prepare ${OUTPUT}: ${_result}")
endif ()
