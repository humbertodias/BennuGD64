# Native builds of a BennuGD program (doc/native.md).
#
#   bennugd_add_native_game (<name> <file.prg> [OUTPUT_DIR <dir>])
#
# 1. bgdc --native writes <name>.c (the processes as C) and <name>.dcb.
# 2. <name>-runtime links that C with bgdi's own sources and libraries.
# 3. bgdc -s appends the DCB to the runtime: <name> is the game, one file.
#
# The target <name> builds all three. Only for builds whose bgdc runs on the
# build machine (not cross builds): bgdc runs at build time.

set (_bennugd_native_dir "${CMAKE_CURRENT_LIST_DIR}")

function (bennugd_add_native_game name prg)
  cmake_parse_arguments (PARSE_ARGV 2 _arg "" "OUTPUT_DIR" "")
  if (NOT TARGET bgdc OR NOT TARGET bgdi)
    message (FATAL_ERROR "bennugd_add_native_game needs the bgdc and bgdi targets")
  endif ()
  if (name MATCHES "^bgdi")
    # bgdi's main treats an executable named bgdi* as the interpreter.
    message (FATAL_ERROR "bennugd_add_native_game: ${name} must not start with bgdi")
  endif ()

  get_filename_component (prg "${prg}" ABSOLUTE)
  set (_dir "${_arg_OUTPUT_DIR}")
  if (NOT _dir)
    set (_dir "${CMAKE_CURRENT_BINARY_DIR}/${name}")
  endif ()
  set (_c "${_dir}/${name}.c")
  set (_dcb "${_dir}/${name}.dcb")
  set (_game "${_dir}/${name}${CMAKE_EXECUTABLE_SUFFIX}")

  add_custom_command (
    OUTPUT "${_c}" "${_dcb}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${_dir}"
    COMMAND $<TARGET_FILE:bgdc> --native "${_c}" -o "${_dcb}" "${prg}"
    DEPENDS bgdc "${prg}"
    COMMENT "bgdc --native ${name}"
    VERBATIM
  )

  # bgdi's sources, with the paths made absolute (they are relative to core/bgdi/src).
  get_target_property (_sources bgdi SOURCES)
  get_target_property (_bgdi_dir bgdi SOURCE_DIR)
  set (_runtime_sources)
  foreach (_source IN LISTS _sources)
    if (NOT IS_ABSOLUTE "${_source}" AND NOT _source MATCHES "^\\$<")
      set (_source "${_bgdi_dir}/${_source}")
    endif ()
    list (APPEND _runtime_sources "${_source}")
  endforeach ()
  get_target_property (_libraries bgdi LINK_LIBRARIES)

  set (_runtime "${name}-runtime")
  add_executable (${_runtime} ${_runtime_sources} "${_c}")
  add_dependencies (${_runtime} bennugd_git_header)
  target_compile_definitions (${_runtime} PRIVATE __BGDI__ DEBUG BGD_NATIVE)
  target_include_directories (${_runtime} PRIVATE
    "${CMAKE_SOURCE_DIR}/core/bgdi/include"
    "${CMAKE_SOURCE_DIR}/core/bgdi/src"
    "${CMAKE_SOURCE_DIR}/core/bgdrtm/src"
    "${CMAKE_SOURCE_DIR}/core"
  )
  target_link_libraries (${_runtime} PRIVATE ${_libraries})
  set_target_properties (${_runtime} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${_dir}")

  add_custom_command (
    OUTPUT "${_game}"
    COMMAND "${CMAKE_COMMAND}"
      -DBGDC=$<TARGET_FILE:bgdc>
      -DRUNTIME=$<TARGET_FILE:${_runtime}>
      -DPRG=${prg}
      -DOUT=${_game}
      -P "${_bennugd_native_dir}/native_pack.cmake"
    DEPENDS bgdc ${_runtime} "${prg}" "${_bennugd_native_dir}/native_pack.cmake"
    COMMENT "Packing ${name}"
    VERBATIM
  )
  add_custom_target (${name} ALL DEPENDS "${_game}")
  set_target_properties (${name} PROPERTIES
    BENNUGD_NATIVE_GAME "${_game}"
    BENNUGD_NATIVE_DCB "${_dcb}"
  )
endfunction ()
