add_library (
  bgdrtm
  ${MODULES}
  fmath.c
  dcbr.c
  sysprocs.c
  copy.c
  misc.c
  instance.c
  interpreter.c
  native.c
  frame_pace.c
  varspace_file.c
  bgd_lowmem.c
  ../../common/debug.c
  ../../common/b_crypt.c
)
target_compile_definitions (bgdrtm PRIVATE __BGDRTM__ DEBUG)
# bgdcore holds the strings, the character tables, the files and folders
# and the engine functions.
target_link_libraries (bgdrtm bennugd_headers bgdcore)
if (USE_LIBDES)
  target_include_directories (bgdrtm PRIVATE ../../3rdparty/des-4.04b)
endif ()

# misc_<platform>.c, bgd_lowmem_<platform>.c… (cmake/TargetPlatform.cmake).
# The folders (dirs.c, dirs_<platform>.c, the glob shims) are in bgdcore.
bennugd_platform_sources (bgdrtm misc bgd_lowmem frame_pace interpreter)
# The file layer (files.c), its I/O backend and the Zeebo and Xbox C library
# shims are in bgdcore (core/bgdcore/CMakeLists.txt).

if (USE_LIBDES)
  target_link_libraries (
    bgdrtm
    ZLIB::ZLIB
    des  
  )
else ()
  target_link_libraries (
    bgdrtm
    ZLIB::ZLIB
    OpenSSL::Crypto
  )
endif ()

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
