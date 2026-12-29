# bgdcore: the engine as plain C functions (bgc_*), see include/bgc.h.
# Static and position independent, so shared modules can link it too.
add_library (bgdcore STATIC src/bgc_math.c src/bgc_rand.c src/bgc_string.c)
target_include_directories (bgdcore PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
set_target_properties (bgdcore PROPERTIES POSITION_INDEPENDENT_CODE ON)
if (NOT WIN32)
  target_link_libraries (bgdcore PUBLIC m)
endif ()
