cmake_minimum_required (VERSION 3.19)

function (resolve_git_version source output)
  execute_process (
    COMMAND git describe --tags --exact-match HEAD
    WORKING_DIRECTORY "${source}" RESULT_VARIABLE _status ERROR_QUIET
    OUTPUT_VARIABLE _version OUTPUT_STRIP_TRAILING_WHITESPACE
  )
  if (NOT _status STREQUAL "0" OR _version STREQUAL "")
    execute_process (
      COMMAND git describe --tags --always --dirty
      WORKING_DIRECTORY "${source}" RESULT_VARIABLE _status ERROR_QUIET
      OUTPUT_VARIABLE _version OUTPUT_STRIP_TRAILING_WHITESPACE
    )
    if (NOT _status STREQUAL "0" OR _version STREQUAL "")
      set (_version dev)
    endif ()
  endif ()
  set ("${output}" "${_version}" PARENT_SCOPE)
endfunction ()

if (CMAKE_SCRIPT_MODE_FILE STREQUAL CMAKE_CURRENT_LIST_FILE)
  get_filename_component (_source "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
  resolve_git_version ("${_source}" _version)
  execute_process (COMMAND "${CMAKE_COMMAND}" -E echo "${_version}" COMMAND_ERROR_IS_FATAL ANY)
endif ()
