# Leave the version empty if Git cannot describe this checkout.
function (git_describe_version executable source output)
  execute_process (
    COMMAND "${executable}" -C "${source}" describe --tags --exact-match HEAD
    RESULT_VARIABLE _status ERROR_QUIET
    OUTPUT_VARIABLE _version OUTPUT_STRIP_TRAILING_WHITESPACE
  )
  if (NOT _status STREQUAL "0" OR _version STREQUAL "")
    execute_process (
      COMMAND "${executable}" -C "${source}" describe --tags --always --dirty
      RESULT_VARIABLE _status ERROR_QUIET
      OUTPUT_VARIABLE _version OUTPUT_STRIP_TRAILING_WHITESPACE
    )
    if (NOT _status STREQUAL "0")
      set (_version "")
    endif ()
  endif ()
  set ("${output}" "${_version}" PARENT_SCOPE)
endfunction ()
