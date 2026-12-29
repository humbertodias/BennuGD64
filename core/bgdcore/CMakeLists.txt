# bgdcore: the engine as plain C functions (bgc_*), see include/bgc.h.
# Static. It is position independent where the project's dependencies are
# (cmake/FetchDeps.cmake sets CMAKE_POSITION_INDEPENDENT_CODE off consoles and
# the web), so shared modules can link it; console toolchains such as PSP's
# cannot generate it.
add_library (bgdcore STATIC src/bgc_math.c src/bgc_mathi.c src/bgc_rand.c src/bgc_string.c src/bgc_time.c)
target_include_directories (bgdcore PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
if (NOT WIN32)
  target_link_libraries (bgdcore PUBLIC m)
endif ()
