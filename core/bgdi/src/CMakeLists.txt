# Every target here (bgdi, bgdi-debug, the PS5 native title) builds from bgdi's sources.
add_compile_definitions (__BGDI__ DEBUG)
include_directories (../include)

if (BENNUGD_LIBRETRO)
  add_library ( bgdi STATIC main.c )
  target_compile_definitions ( bgdi PRIVATE SDL_MAIN_HANDLED=1 )
elseif (ANDROID)
  add_library ( bgdi SHARED main.c )
  set_target_properties ( bgdi PROPERTIES OUTPUT_NAME "main" )
else ()
  add_executable (
    bgdi
    main.c
  )
endif ()

# main_<platform>.c (cmake/TargetPlatform.cmake).
bennugd_platform_sources (bgdi main)

add_dependencies ( bgdi bennugd_git_header )

if (USE_LIBDES)
  target_link_libraries (
    bgdi
    bgdrtm
    ZLIB::ZLIB
    des
  )
else ()
  target_link_libraries (
    bgdi
    bgdrtm
    ZLIB::ZLIB
    OpenSSL::Crypto
  )
endif ()

# The rest of what a platform needs: sources, libraries, bundle, post-build steps.
include ("${CMAKE_SOURCE_DIR}/ports/${BENNUGD_TARGET_PLATFORM}/cmake/bgdi.cmake" OPTIONAL)

# bgdi-debug: the same interpreter with the IDE integrations (--debug, --embedded).
# It links the IDE copies of the few runtime and module sources that change with them
# (cmake/IdeVariant.cmake) ahead of the libraries that bgdi uses unchanged.
if (BENNUGD_IDE_DEFINITIONS)
  get_target_property (_bgdi_sources bgdi SOURCES)
  get_target_property (_bgdi_libraries bgdi LINK_LIBRARIES)
  add_executable (bgdi-debug ${_bgdi_sources})
  bennugd_link_ide_objects (bgdi-debug)
  target_compile_definitions (bgdi-debug PRIVATE ${BENNUGD_IDE_DEFINITIONS})
  target_link_libraries (bgdi-debug ${_bgdi_libraries})
  add_dependencies (bgdi-debug bennugd_git_header)
  if (EMSCRIPTEN)
    bennugd_emscripten_link (bgdi-debug)
  elseif (NOT WIN32)
    # --listen filters the detached game output on a thread.
    find_package (Threads REQUIRED)
    target_link_libraries (bgdi-debug Threads::Threads)
  endif ()
endif ()

# BENNUGD_NATIVE_PRG: bgdi is that program, built native (doc/native.md), and
# every port packages it as it packages bgdi. A bgdc that runs on the build
# machine writes the C (cmake/HostBgdc.cmake); a .c is that C already, as
# bgdc --native or --project wrote it, with its DCB inside. Added after
# bgdi-debug, which stays the interpreter.
set (BENNUGD_NATIVE_PRG "" CACHE FILEPATH "Build bgdi as this program (.prg, or the .c bgdc --native wrote), native (doc/native.md)")
set (BENNUGD_NATIVE_FILES "" CACHE STRING "Files to embed in the native program's DCB (bgdc -f), relative to its folder")
option (BENNUGD_NATIVE_STANDALONE "Build the native program without the interpreter and bgdrtm (static builds)" OFF)
if (BENNUGD_NATIVE_PRG)
  include ("${CMAKE_SOURCE_DIR}/cmake/NativeGame.cmake")   # bennugd_native_c_options
  get_filename_component (_native_prg "${BENNUGD_NATIVE_PRG}" ABSOLUTE)
  if (NOT EXISTS "${_native_prg}")
    message (FATAL_ERROR "BENNUGD_NATIVE_PRG: ${_native_prg} does not exist")
  endif ()
  get_filename_component (_native_prg_dir "${_native_prg}" DIRECTORY)
  get_filename_component (_native_name "${_native_prg}" NAME_WE)
  set (_native_dir "${CMAKE_CURRENT_BINARY_DIR}/native")
  set (_native_c "${_native_dir}/${_native_name}.c")
  set (_native_dcb "${_native_dir}/${_native_name}.dcb")
  get_filename_component (_native_ext "${_native_prg}" LAST_EXT)
  string (TOLOWER "${_native_ext}" _native_ext)
  if (_native_ext STREQUAL ".c")
    if (BENNUGD_NATIVE_FILES)
      message (FATAL_ERROR "BENNUGD_NATIVE_FILES: the DCB is already in ${_native_prg}; embed files when writing it (bgdc -f)")
    endif ()
    set (_native_c "${_native_prg}")
  elseif (INTERPRETER_ONLY AND NOT CMAKE_CROSSCOMPILING)
    message (FATAL_ERROR "BENNUGD_NATIVE_PRG needs bgdc (INTERPRETER_ONLY is set)")
  endif ()

  # A .prg: the bgdc of the build machine writes its C, embedding the files.
  if (NOT _native_ext STREQUAL ".c")
    set (_native_files_args)
    set (_native_files_deps)
    foreach (_file IN LISTS BENNUGD_NATIVE_FILES)
      list (APPEND _native_files_args "${_file}")
      list (APPEND _native_files_deps "${_native_prg_dir}/${_file}")
    endforeach ()
    if (_native_files_args)
      list (PREPEND _native_files_args -f)   # -f takes every argument after it: keep it last
    endif ()

    include ("${CMAKE_SOURCE_DIR}/cmake/HostBgdc.cmake")
    bennugd_host_bgdc (_native_bgdc)
    add_custom_command (
      OUTPUT "${_native_c}" "${_native_dcb}"
      COMMAND "${CMAKE_COMMAND}" -E make_directory "${_native_dir}"
      COMMAND "${_native_bgdc}" --native "${_native_c}" -o "${_native_dcb}" "${_native_prg}" ${_native_files_args}
      WORKING_DIRECTORY "${_native_prg_dir}"
      # The bgdc file too: the target alone orders the steps, and a new bgdc
      # would not write the C again.
      DEPENDS bennugd_host_bgdc_target "${_native_bgdc}" "${_native_prg}" ${_native_files_deps}
      COMMENT "bgdc --native ${_native_name}"
      VERBATIM
    )
  endif ()
  # bgdi, and the executables a port makes from bgdi's sources before this
  # point (the PS5 title's, ports/ps5/cmake/native-title.cmake).
  foreach (_native_target IN ITEMS bgdi bgdi_ps5_native_pie)
    if (NOT TARGET ${_native_target})
      continue ()
    endif ()
    target_sources (${_native_target} PRIVATE "${_native_c}")
    bennugd_native_c_options ("${_native_c}")
    target_compile_definitions (${_native_target} PRIVATE BGD_NATIVE)
    # The C calls bgdcore directly (bgdcore_native.h). Each target keeps the
    # signature of its other target_link_libraries: bgdi's plain, the PS5
    # title's with PRIVATE.
    if (_native_target STREQUAL "bgdi")
      target_link_libraries (bgdi bgdcore)
    else ()
      target_link_libraries (${_native_target} PRIVATE bgdcore)
    endif ()
    target_include_directories (${_native_target} PRIVATE
      "${CMAKE_SOURCE_DIR}/core/bgdrtm/src"
      "${CMAKE_SOURCE_DIR}/core"
    )
  endforeach ()
  # Without the interpreter: bgdi's main and the game's C, which hands
  # bgdcore the modules the program imports, over bgdrtm's libraries
  # (bgdcore, the modules: the linker keeps the imported ones), not bgdrtm;
  # the C stops the build if bgdc left instructions to the interpreter.
  if (BENNUGD_NATIVE_STANDALONE)
    if (NOT STATIC_MODULES OR BENNUGD_LIBRETRO)
      message (FATAL_ERROR "BENNUGD_NATIVE_STANDALONE needs a static build (STATIC_MODULES), and no Libretro core")
    endif ()
    get_target_property (_bgdi_libraries bgdi LINK_LIBRARIES)
    get_target_property (_bgdrtm_libraries bgdrtm LINK_LIBRARIES)
    list (REMOVE_ITEM _bgdi_libraries bgdrtm)
    list (REMOVE_ITEM _bgdrtm_libraries bgdrtm)
    set_property (TARGET bgdi PROPERTY LINK_LIBRARIES ${_bgdi_libraries} ${_bgdrtm_libraries})
    target_compile_definitions (bgdi PRIVATE BGD_STANDALONE)
    message (STATUS "bgdi is ${_native_prg}, native, without the interpreter")
  else ()
    message (STATUS "bgdi is ${_native_prg}, native")
  endif ()
endif ()
