add_library (
  bgdrtm
  ${MODULES}
  sysprocs.c
  interpreter.c
  ../../common/debug.c
)
target_compile_definitions (bgdrtm PRIVATE __BGDRTM__ DEBUG)
# bgdcore holds the strings, the character tables, the files and folders
# and the engine functions.
target_link_libraries (bgdrtm bennugd_headers bgdcore)
if (USE_LIBDES)
  target_include_directories (bgdrtm PRIVATE ../../3rdparty/des-4.04b)
endif ()

# interpreter_<platform>.c (cmake/TargetPlatform.cmake). The start and end of
# the runtime (misc.c, misc_<platform>.c), the frame pace, fixed point and
# the installing of translated processes are in bgdcore.
# The processes (instances, the scheduler, the hooks) and the allocator of
# their memory (bgd_lowmem.c) are in bgdcore.
# The folders (dirs.c, dirs_<platform>.c, the glob shims) are in bgdcore.
bennugd_platform_sources (bgdrtm interpreter)
# The file layer (files.c), its I/O backend and the Zeebo and Xbox C library
# shims are in bgdcore (core/bgdcore/CMakeLists.txt).

# DES (b_crypt.c, mod_crypt's engine) is in bgdcore, with its library.
target_link_libraries (bgdrtm ZLIB::ZLIB)

if (UNIX OR (BENNUGD_CONSOLE AND NOT BENNUGD_PLATFORM_XBOX) OR BENNUGD_TARGET_PLATFORM MATCHES "^(ios|tvos)$")
  target_link_libraries ( bgdrtm m )
endif ()
if (BENNUGD_PLATFORM_PS2)
  target_link_libraries ( bgdrtm ${BENNUGD_SDL3_TARGET} )
endif ()
if (NOT STATIC_MODULES)
  target_link_libraries ( bgdrtm ${CMAKE_DL_LIBS} )
endif ()

# Static builds link every module into the runtime (BennuModule.cmake lists them).
if (STATIC_MODULES)
  list (TRANSFORM BENNUGD_MODULE_DIRS REPLACE "^lib" "" OUTPUT_VARIABLE _bgdrtm_modules)
  # Not in the static module table (core/include/fake_dl.h).
  list (REMOVE_ITEM _bgdrtm_modules mod_mathi)
  target_link_libraries (bgdrtm ${_bgdrtm_modules})
endif ()

# Compiled again with the IDE integrations for bgdi-debug. strings.c and
# files.c are bgdcore's: their IDE copies, compiled with bgdrtm's settings
# (__BGDRTM__), go in bgdi-debug before bgdcore's, which the linker then
# leaves out.
bennugd_ide_sources (bgdrtm interpreter.c ../../bgdcore/src/strings.c ../../bgdcore/src/files.c)
