add_executable (
  bgdc
  main.c
  main_core.c
  token.c
  identifier.c
  segment.c
  constants.c
  strings.c
  varspace.c
  procedure.c
  codeblock.c
  c_main.c
  c_data.c
  c_code.c
  c_debug.c
  c_symbols.c
  dcbw.c
  native_c.c
  native_project.c
  error.c
  sysstub.c
  typedef.c
  ../../common/debug.c
  ../../common/b_crypt.c
  ../../bgdcore/src/files.c   # its own copy: bgdc does not link bgdcore
  ../../common/xctype.c
)

target_compile_definitions (bgdc PRIVATE __BGDC__)
# The checkout a C project (bgdc --project) builds with, by default.
set_property (SOURCE native_project.c APPEND PROPERTY COMPILE_DEFINITIONS "BGDC_SOURCE_DIR=\"${CMAKE_SOURCE_DIR}\"")
target_include_directories (bgdc PRIVATE ../include ../../include)
# bgdc --native reads the table of the functions it calls in bgdcore (headers only).
target_include_directories (bgdc PRIVATE ../../bgdcore/include)
# The module export tables (fake_dl.h) reach the bitmaps' headers (types only).
target_include_directories (bgdc PRIVATE ../../bgdcore/include/gfx)
# Static builds embed the module export tables (core/include/fake_dl.h).
if (STATIC_MODULES)
  list (TRANSFORM BENNUGD_MODULE_DIRS PREPEND "${CMAKE_SOURCE_DIR}/modules/" OUTPUT_VARIABLE _bgdc_modules)
  target_include_directories (bgdc PRIVATE ${_bgdc_modules})
endif ()

include (${CMAKE_SOURCE_DIR}/cmake/FilesNative.cmake)
bennugd_files_native (bgdc)

add_dependencies ( bgdc bennugd_git_header )

if (USE_LIBDES)
  target_link_libraries (
    bgdc
    ZLIB::ZLIB
    des
  )
else ()
  target_link_libraries (
    bgdc
    ZLIB::ZLIB
    OpenSSL::Crypto
  )
endif ()

if (WIN32)
  target_link_libraries (bgdc shlwapi)
endif ()

if (CMAKE_SYSTEM_NAME MATCHES "WASI")
  set_target_properties (bgdc PROPERTIES SUFFIX ".wasm")
endif ()
