# bgdi on PS5. Included by core/bgdi/src/CMakeLists.txt after it defines bgdi;
# paths without a directory are in core/bgdi/src.

target_sources (bgdi PRIVATE "${CMAKE_SOURCE_DIR}/ports/ps5/src/ps5_log.c" "${CMAKE_SOURCE_DIR}/ports/ps5/src/ps5_platform.c")

# The libretro core links the platform libraries itself (ports/libretro/src).
if (BENNUGD_LIBRETRO)
  return ()
endif ()

target_link_libraries (
  bgdi
  ${BENNUGD_SDL3_TARGET}
  ${BENNUGD_SDL3_MIXER_TARGET}
  pthread
  ScePad
  SceUserService
  SceVideoOut
  SceSystemService
  m
  SceAudioOut
)

if (BENNUGD_PS5_NATIVE_TITLE)
  include ("${CMAKE_SOURCE_DIR}/ports/ps5/cmake/native-title.cmake")
endif ()
