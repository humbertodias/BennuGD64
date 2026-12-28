# bgdi on Wii. Included by core/bgdi/src/CMakeLists.txt after it defines bgdi;
# paths without a directory are in core/bgdi/src.

target_sources (bgdi PRIVATE "${CMAKE_SOURCE_DIR}/ports/wii/src/main_wii_posix.c")

# The libretro core links the platform libraries itself (ports/libretro/src).
if (BENNUGD_LIBRETRO)
  return ()
endif ()

target_link_libraries (
  bgdi
  ${BENNUGD_SDL3_TARGET}
  "-Wl,--start-group"
  wiiuse
  bte
  wiikeyboard
  aesnd
  fat
  ogc
  m
  "-Wl,--end-group"
)
