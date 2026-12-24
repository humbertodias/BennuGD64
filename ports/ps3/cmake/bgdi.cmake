# bgdi on PS3. Included by core/bgdi/src/CMakeLists.txt after it defines bgdi;
# paths without a directory are in core/bgdi/src.

# The libretro core links the platform libraries itself (ports/libretro/src).
if (BENNUGD_LIBRETRO)
  return ()
endif ()

target_link_libraries (
  bgdi
  ${BENNUGD_SDL3_TARGET}
  ${BENNUGD_SDL3_MIXER_TARGET}
  "-Wl,--start-group"
  gcm_sys
  rsx
  sysutil
  io
  audio
  rt
  lv2
  m
  z
  "-Wl,--end-group"
)
