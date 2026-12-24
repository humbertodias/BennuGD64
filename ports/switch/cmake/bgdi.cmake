# bgdi on Nintendo Switch. Included by core/bgdi/src/CMakeLists.txt after it defines bgdi;
# paths without a directory are in core/bgdi/src.

# The libretro core links the platform libraries itself (ports/libretro/src).
if (BENNUGD_LIBRETRO)
  return ()
endif ()

target_link_libraries (
  bgdi
  ${BENNUGD_SDL3_TARGET}
  "-Wl,--start-group"
  EGL
  glapi
  drm_nouveau
  nx
  m
  stdc++
  "-Wl,--end-group"
)
