cmake_minimum_required (VERSION 3.19)

# Docker launcher. Run from anywhere:
#   cmake -P scripts/build.cmake <preset|port>          build a configure preset (a port alone builds <port>-package)
#   cmake -P scripts/build.cmake <port> image|shell     build the toolchain image, or open a shell in it
#   cmake -P scripts/build.cmake <port> image-config    print the image settings (used by CI)
#   cmake -P scripts/build.cmake <preset|port> clean    delete the preset's build and install directories
#   cmake -P scripts/build.cmake --build-config <preset|port>   print the preset, build and install directories
# Builds the port's toolchain image, then runs the preset in it.
# Native builds do not need this script: use the CMake presets directly.

get_filename_component (_source "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
set (_cmake_dir "${_source}/ports/shared/cmake")
include ("${_cmake_dir}/BuildConfig.cmake")
include ("${_cmake_dir}/DockerCommand.cmake")
include ("${_cmake_dir}/GitVersion.cmake")
include ("${_cmake_dir}/Versions.cmake")

# Exports every versions.env entry to the environment of the commands below.
load_versions ("${_source}/versions.env" _versions)

# Read the launcher's arguments: after "--" if given, else after the script file.
set (_first 0)
while (_first LESS CMAKE_ARGC AND NOT CMAKE_ARGV${_first} STREQUAL "--")
  math (EXPR _first "${_first} + 1")
endwhile ()
if (_first EQUAL CMAKE_ARGC)
  set (_first 0)
  while (_first LESS CMAKE_ARGC AND NOT CMAKE_ARGV${_first} STREQUAL "-P")
    math (EXPR _first "${_first} + 1")
  endwhile ()
  math (EXPR _first "${_first} + 1")
endif ()
set (_args)
math (EXPR _index "${_first} + 1")
while (_index LESS CMAKE_ARGC)
  list (APPEND _args "${CMAKE_ARGV${_index}}")
  math (EXPR _index "${_index} + 1")
endwhile ()

set (_usage
  "usage: cmake -P scripts/build.cmake [--build-config] <preset|port>\n"
  "       cmake -P scripts/build.cmake <port> image|shell|image-config\n"
  "       cmake -P scripts/build.cmake <preset|port> clean\n"
  "See BUILDING.md for the presets each port builds.")
list (LENGTH _args _count)
set (_config_only OFF)
set (ACTION build)
if (_count EQUAL 2 AND _args MATCHES "^--build-config;")
  set (_config_only ON)
  list (GET _args 1 _name)
elseif (_count EQUAL 1)
  list (GET _args 0 _name)
elseif (_count EQUAL 2 AND _args MATCHES ";clean$")
  list (GET _args 0 _name)
  set (ACTION clean)
elseif (_count EQUAL 2)
  list (GET _args 0 PLATFORM)
  list (GET _args 1 ACTION)
  if (NOT ACTION MATCHES "^(image|image-config|shell)$"
      OR NOT EXISTS "${_source}/ports/${PLATFORM}/Dockerfile")
    message (FATAL_ERROR ${_usage})
  endif ()
else ()
  message (FATAL_ERROR ${_usage})
endif ()

# Clean works for every configure preset, native ones included, and needs no Docker.
if (ACTION STREQUAL "clean")
  load_preset_index ("${_source}")
  find_configure_preset ("${_name}" _preset)
  if (_preset STREQUAL "")
    find_configure_preset ("${_name}-package" _preset)
  endif ()
  if (_preset STREQUAL "")
    message (FATAL_ERROR "Unknown configure preset or port '${_name}'. Run cmake --list-presets.")
  endif ()
  # The native and the Docker build trees, and the installDir (native presets such as
  # host have none).
  set (_dirs)
  foreach (_prefix IN ITEMS "" "${BENNUGD_DOCKER_BUILD_PREFIX}")
    set (ENV{BENNUGD_BUILD_PREFIX} "${_prefix}")
    preset_directory ("${_source}" "${_preset}" binaryDir _dir CHECKOUT)
    list (APPEND _dirs "${_dir}")
  endforeach ()
  string (JSON _type ERROR_VARIABLE _error TYPE "${_preset}" installDir)
  if (NOT _error)
    preset_directory ("${_source}" "${_preset}" installDir _dir CHECKOUT)
    list (APPEND _dirs "${_dir}")
  endif ()
  foreach (_dir IN LISTS _dirs)
    file (RELATIVE_PATH _relative "${_source}" "${_dir}")
    message (STATUS "Removing ${_relative}")
    file (REMOVE_RECURSE "${_dir}")
  endforeach ()
  return ()
endif ()

set (NATIVE_APPLE_SIM OFF)
if (ACTION STREQUAL "build")
  load_preset_index ("${_source}")
  resolve_build_config ("${_name}")
endif ()

if (_config_only)
  print_lines ("${PRESET}\n${BUILD_DIR}\n${INSTALL_DIR}")
  return ()
endif ()
if (ACTION STREQUAL "image-config")
  include ("${_cmake_dir}/DockerConfig.cmake")
  docker_image_settings (_image_settings)
  print_lines ("${_image_settings}")
  return ()
endif ()

if (NOT NATIVE_APPLE_SIM)
  find_program (_docker docker)
  if (NOT _docker)
    message (FATAL_ERROR "Docker is required (https://docs.docker.com/get-docker/).")
  endif ()
endif ()

# CI builds the image with Buildx and its cache first, then sets SKIP_DOCKER_BUILD=1.
if (ACTION STREQUAL "image" OR (NOT NATIVE_APPLE_SIM AND NOT "$ENV{SKIP_DOCKER_BUILD}" STREQUAL "1"))
  set (MODE image)
  docker_command (_command)
  run_args ("${_command}")
endif ()
if (ACTION STREQUAL "image")
  return ()
endif ()

if (ACTION STREQUAL "shell")
  set (MODE shell)
  docker_command (_command)
  run_args ("${_command}")
  return ()
endif ()

if ("$ENV{BENNUGD_VERSION}" STREQUAL "")
  resolve_git_version ("${_source}" _version)
  set (ENV{BENNUGD_VERSION} "${_version}")
endif ()
if (NATIVE_APPLE_SIM)
  set (_command "")
  append_args (_command "${CMAKE_COMMAND}" "-DPRESET=${PRESET}" -DBUILD_CONFIG=Debug
    -P "${_cmake_dir}/BuildPreset.cmake")
else ()
  set (MODE package)
  docker_command (_command)
endif ()
run_args ("${_command}")
