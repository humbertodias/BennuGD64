# Native builds of a BennuGD program (doc/native.md).
#
#   bennugd_add_native_game (<name> <file.prg> [OUTPUT_DIR <dir>] [FILES <file>...] [PROJECT] [STANDALONE])
#
# FILES are embedded in the DCB (bgdc -f), named by their path relative to the
# folder of <file.prg>, where bgdc runs.
#
# 1. bgdc --native writes <name>.c (the processes as C, and the DCB as an
#    array) and <name>.dcb (the same DCB, for bgdi).
# 2. The executable <name> links that C with bgdi's own sources and libraries.
#    It loads its DCB from memory: the game is that one file.
#
# With PROJECT, bgdc --project writes a C project in <dir>/project instead
# (src/<program>.c, <program>.dcb, its CMake files), and the executable links
# that project's C: the property BENNUGD_NATIVE_PROJECT names the folder.
#
# With STANDALONE, the executable has no interpreter and does not link bgdrtm:
# bgdi's main and the game's C, which hands bgdcore the modules the program
# imports (fake_dl.h), over bgdcore and the modules: the linker keeps the
# imported ones. bgdc must have translated every instruction (the C stops
# the build otherwise). Static builds only (STATIC_MODULES).
#
# Only for builds whose bgdc runs on the build machine (not cross builds):
# bgdc runs at build time.

# The C bgdc writes rounds each float operation as the interpreter does, one
# instruction at a time: no fused multiply-add, which GCC makes by default on
# arm64 (-ffp-contract=fast) and which rounds once where the interpreter
# rounds twice. Set where the target that compiles the C is made.
function (bennugd_native_c_options c)
  set_source_files_properties ("${c}" PROPERTIES COMPILE_OPTIONS
    "$<$<C_COMPILER_ID:GNU,Clang,AppleClang>:-ffp-contract=off>")
endfunction ()

function (bennugd_add_native_game name prg)
  cmake_parse_arguments (PARSE_ARGV 2 _arg "PROJECT;STANDALONE" "OUTPUT_DIR" "FILES")
  if (NOT TARGET bgdc OR NOT TARGET bgdi)
    message (FATAL_ERROR "bennugd_add_native_game needs the bgdc and bgdi targets")
  endif ()

  get_filename_component (prg "${prg}" ABSOLUTE)
  set (_dir "${_arg_OUTPUT_DIR}")
  if (NOT _dir)
    set (_dir "${CMAKE_CURRENT_BINARY_DIR}/${name}")
  endif ()
  set (_c "${_dir}/${name}.c")
  set (_dcb "${_dir}/${name}.dcb")
  get_filename_component (_prg_dir "${prg}" DIRECTORY)
  set (_files_args)
  set (_files_deps)
  foreach (_file IN LISTS _arg_FILES)
    get_filename_component (_abs "${_file}" ABSOLUTE BASE_DIR "${_prg_dir}")
    file (RELATIVE_PATH _rel "${_prg_dir}" "${_abs}")
    list (APPEND _files_args "${_rel}")
    list (APPEND _files_deps "${_abs}")
  endforeach ()
  if (_files_args)
    list (PREPEND _files_args -f)   # -f takes every argument after it: keep it last
  endif ()

  set (_project "")
  set (_standalone_args)
  if (_arg_STANDALONE)
    set (_standalone_args --standalone)   # bgdc refuses code left to the interpreter
  endif ()
  if (_arg_PROJECT)
    get_filename_component (_prg_name "${prg}" NAME_WE)
    set (_project "${_dir}/project")
    set (_c "${_project}/src/${_prg_name}.c")
    set (_dcb "${_project}/${_prg_name}.dcb")
    set (_bgdc_args --project "${_project}" --bennugd "${CMAKE_SOURCE_DIR}" ${_standalone_args})
  else ()
    set (_bgdc_args --native "${_c}" -o "${_dcb}" ${_standalone_args})
  endif ()
  add_custom_command (
    OUTPUT "${_c}" "${_dcb}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${_dir}"
    COMMAND $<TARGET_FILE:bgdc> ${_bgdc_args} "${prg}" ${_files_args}
    WORKING_DIRECTORY "${_prg_dir}"
    DEPENDS bgdc "${prg}" ${_files_deps}
    COMMENT "bgdc ${_bgdc_args} ${name}"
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
  set (_standalone_definitions)
  if (_arg_STANDALONE)
    if (NOT STATIC_MODULES)
      message (FATAL_ERROR "bennugd_add_native_game STANDALONE needs STATIC_MODULES")
    endif ()
    # bgdrtm's libraries (bgdcore, every module...), not bgdrtm itself.
    get_target_property (_libraries bgdrtm LINK_LIBRARIES)
    list (REMOVE_ITEM _libraries bgdrtm)
    set (_standalone_definitions BGD_STANDALONE)
  endif ()

  add_executable (${name} ${_runtime_sources} "${_c}")
  bennugd_native_c_options ("${_c}")
  add_dependencies (${name} bennugd_git_header)
  target_compile_definitions (${name} PRIVATE __BGDI__ DEBUG BGD_NATIVE ${_standalone_definitions})
  target_include_directories (${name} PRIVATE
    "${CMAKE_SOURCE_DIR}/core/bgdi/include"
    "${CMAKE_SOURCE_DIR}/core/bgdi/src"
    "${CMAKE_SOURCE_DIR}/core/bgdrtm/src"
    "${CMAKE_SOURCE_DIR}/core"
  )
  target_link_libraries (${name} PRIVATE ${_libraries} bgdcore)   # direct calls (bgdcore_native.h)
  set_target_properties (${name} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${_dir}"
    BENNUGD_NATIVE_GAME "$<TARGET_FILE:${name}>"
    BENNUGD_NATIVE_DCB "${_dcb}"
    BENNUGD_NATIVE_PROJECT "${_project}"
  )
endfunction ()
