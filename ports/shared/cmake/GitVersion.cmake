cmake_minimum_required (VERSION 3.19)

include ("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/GitDescribe.cmake")

function (resolve_git_version source output)
  git_describe_version (git "${source}" _version)
  if (_version STREQUAL "")
    set (_version dev)
  endif ()
  set ("${output}" "${_version}" PARENT_SCOPE)
endfunction ()

if (CMAKE_SCRIPT_MODE_FILE STREQUAL CMAKE_CURRENT_LIST_FILE)
  get_filename_component (_source "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
  resolve_git_version ("${_source}" _version)
  execute_process (COMMAND "${CMAKE_COMMAND}" -E echo "${_version}" COMMAND_ERROR_IS_FATAL ANY)
endif ()
