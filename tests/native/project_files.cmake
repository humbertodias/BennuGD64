# cmake -DPROJECT=<dir> -DNAME=<program> -DSOURCE=<checkout> -P project_files.cmake
# Checks a project bgdc --project wrote: its files are there, it records the
# checkout, and its CMakeLists.txt configures (without building the game).
foreach (_file CMakeLists.txt build.cmake README.md .gitignore "src/${NAME}.c" "${NAME}.dcb")
  if (NOT EXISTS "${PROJECT}/${_file}")
    message (FATAL_ERROR "${PROJECT}: no ${_file}")
  endif ()
endforeach ()
file (READ "${PROJECT}/CMakeLists.txt" _lists)
string (FIND "${_lists}" "set (BENNUGD64_SOURCE \"${SOURCE}\"" _at)
if (_at EQUAL -1)
  message (FATAL_ERROR "${PROJECT}/CMakeLists.txt does not record ${SOURCE}")
endif ()
file (READ "${PROJECT}/src/${NAME}.c" _c)
string (FIND "${_c}" "VMN_FORMAT" _at)
if (_at EQUAL -1)
  message (FATAL_ERROR "${PROJECT}/src/${NAME}.c does not check VMN_FORMAT")
endif ()
set (_build "${PROJECT}/../project-configure")
file (REMOVE_RECURSE "${_build}")
execute_process (COMMAND "${CMAKE_COMMAND}" -S "${PROJECT}" -B "${_build}" -DGAME_TITLE=Test
  RESULT_VARIABLE _result OUTPUT_VARIABLE _out ERROR_VARIABLE _out)
if (NOT _result EQUAL 0)
  message (FATAL_ERROR "${PROJECT} does not configure:\n${_out}")
endif ()
# Another checkout that is not one is refused when configuring.
execute_process (COMMAND "${CMAKE_COMMAND}" -S "${PROJECT}" -B "${_build}-bad" -DBENNUGD64_SOURCE=${PROJECT}
  RESULT_VARIABLE _result OUTPUT_QUIET ERROR_QUIET)
file (REMOVE_RECURSE "${_build}" "${_build}-bad")
if (_result EQUAL 0)
  message (FATAL_ERROR "${PROJECT} configured with a folder that is not a checkout")
endif ()
message (STATUS "${PROJECT}: files, checkout and configure as expected")
