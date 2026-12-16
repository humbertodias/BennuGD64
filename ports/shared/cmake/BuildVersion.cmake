cmake_minimum_required (VERSION 3.19)

if (NOT DEFINED BUILD_DIR OR BUILD_DIR STREQUAL "")
  message (FATAL_ERROR "Set BUILD_DIR to the CMake build directory")
endif ()

file (READ "${BUILD_DIR}/generated/VERSION" _version)
string (ASCII 11 12 _vertical_space)
string (REGEX REPLACE "[ \t\r\n${_vertical_space}]+" "" _version "${_version}")
if (_version STREQUAL "")
  set (_version dev)
endif ()

# Emit the version as a GitHub Actions step output.
execute_process (COMMAND "${CMAKE_COMMAND}" -E echo "version=${_version}" COMMAND_ERROR_IS_FATAL ANY)
