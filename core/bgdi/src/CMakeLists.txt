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
