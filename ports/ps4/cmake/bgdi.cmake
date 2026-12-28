# bgdi on PS4. Included by core/bgdi/src/CMakeLists.txt after it defines bgdi;
# paths without a directory are in core/bgdi/src.

target_sources (bgdi PRIVATE "${CMAKE_SOURCE_DIR}/ports/ps4/src/ps4_log.c" "${CMAKE_SOURCE_DIR}/ports/ps4/src/ps4_platform.c")

# The libretro core links the platform libraries itself (ports/libretro/src).
if (BENNUGD_LIBRETRO)
  return ()
endif ()

target_link_libraries (
  bgdi
  ${BENNUGD_SDL3_TARGET}
  ${BENNUGD_SDL3_MIXER_TARGET}
  c
  c++
  kernel
  pthread
  ScePad
  SceUserService
  SceVideoOut
  SceAudioOut
  SceSystemService
  m
)
