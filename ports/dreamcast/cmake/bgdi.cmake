# bgdi on Dreamcast. Included by core/bgdi/src/CMakeLists.txt after it defines bgdi;
# paths without a directory are in core/bgdi/src.

target_sources (bgdi PRIVATE "${CMAKE_SOURCE_DIR}/ports/dreamcast/src/pvr_dr_compat.c")

# The libretro core links the platform libraries itself (ports/libretro/src).
if (BENNUGD_LIBRETRO)
  return ()
endif ()

target_link_libraries (
  bgdi
  ${BENNUGD_SDL3_TARGET}
  m
  pthread
  GL
)
