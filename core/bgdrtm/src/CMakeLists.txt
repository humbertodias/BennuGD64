add_library (
  bgdrtm
  ${MODULES}
  fmath.c
  dcbr.c
  sysprocs.c
  strings.c
  dirs.c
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
  ../../common/files.c
  ../../common/xctype.c
)
target_compile_definitions (bgdrtm PRIVATE __BGDRTM__ DEBUG)
target_link_libraries (bgdrtm bennugd_headers bgdcore)   # strings.c uses bgdcore (string_find)
if (USE_LIBDES)
  target_include_directories (bgdrtm PRIVATE ../../3rdparty/des-4.04b)
endif ()

# misc_<platform>.c, dirs_<platform>.c… (cmake/TargetPlatform.cmake)
bennugd_platform_sources (bgdrtm misc dirs bgd_lowmem frame_pace interpreter)
if (NOT BENNUGD_TARGET_PLATFORM MATCHES "^(wii|xbox360)$")
  target_sources (bgdrtm PRIVATE dirs_native.c)
endif ()
if (BENNUGD_TARGET_PLATFORM MATCHES "^(switch|dreamcast|wii|ps2|vita|ps3|ps4|ps5|zeebo)$")
  target_sources (bgdrtm PRIVATE nx_glob.c)
endif ()
if (BENNUGD_PLATFORM_XBOX360)
  target_sources (bgdrtm PRIVATE "${CMAKE_SOURCE_DIR}/ports/xbox360/src/xbox360_glob.c")
endif ()
if (BENNUGD_PLATFORM_ZEEBO)
  target_sources (bgdrtm PRIVATE
    "${CMAKE_SOURCE_DIR}/ports/zeebo/src/zeebo_dirent.c"
    "${CMAKE_SOURCE_DIR}/ports/zeebo/src/zeebo_posix.c"
    "${CMAKE_SOURCE_DIR}/ports/zeebo/src/zeebo_file.c"
    "${CMAKE_SOURCE_DIR}/ports/zeebo/src/zeebo_time.c"
  )
endif ()
if (BENNUGD_PLATFORM_XBOX)
  target_sources (bgdrtm PRIVATE "${CMAKE_SOURCE_DIR}/ports/xbox/src/xbox_compat.c")
endif ()

include (${CMAKE_SOURCE_DIR}/cmake/FilesNative.cmake)
bennugd_files_native (bgdrtm)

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

# Compiled again with the IDE integrations for bgdi-debug.
bennugd_ide_sources (bgdrtm interpreter.c strings.c ../../common/files.c)
