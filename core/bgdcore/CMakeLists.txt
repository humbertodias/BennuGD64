# bgdcore: the engine as plain C functions (bgc_*), see include/bgc.h.
# Static. It is position independent where the project's dependencies are
# (cmake/FetchDeps.cmake sets CMAKE_POSITION_INDEPENDENT_CODE off consoles and
# the web), so shared modules can link it; console toolchains such as PSP's
# cannot generate it.
add_library (bgdcore STATIC src/bgc_math.c src/bgc_mathi.c src/bgc_mem.c src/bgc_rand.c src/bgc_regex.c
  src/bgc_sort.c src/bgc_string.c src/bgc_time.c src/regex.c)
target_include_directories (bgdcore PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
# bgd_platform.h (macros only). The bundled regex.h stays in src: it would hide
# the system one from whoever links bgdcore.
target_include_directories (bgdcore PRIVATE "${CMAKE_SOURCE_DIR}/core/include")
# The bundled GNU regex expects autoconf feature macros.
set_source_files_properties (src/regex.c PROPERTIES COMPILE_DEFINITIONS "STDC_HEADERS;HAVE_STRING_H")
# MSVC has no POSIX alloca in the link model used here; use malloc instead.
if (WIN32)
  set_property (SOURCE src/regex.c APPEND PROPERTY COMPILE_DEFINITIONS REGEX_MALLOC)
endif ()
if (NOT WIN32)
  target_link_libraries (bgdcore PUBLIC m)
endif ()
