add_definitions (-D__LIBRENDER)

include_directories (
  ../../core/include
  ../../core/bgdrtm/include
  ../libblit
  ../libvideo
  ../libgrbase
)

add_library (
  render
  ${MODULES}
  librender.c
  g_fade.c
  g_frame.c
  g_stats.c
  g_instance.c
  g_object.c
  g_rects.c
  g_screen.c
  scaler_hq2x.c
  scaler_normal.c
  scaler_scale2x.c
  scaler_scanline.c
)

if (PLATFORM_PSP OR PSP)
  target_sources (render PRIVATE g_frame_psp.c)
endif ()
if (PLATFORM_VITA OR VITA)
  target_sources (render PRIVATE g_frame_vita.c)
endif ()
if (PLATFORM_PS2 OR PS2)
  target_sources (render PRIVATE g_frame_ps2.c)
endif ()
if (PLATFORM_ZEEBO OR ZEEBO)
  target_sources (render PRIVATE g_frame_zeebo.c)
endif ()
if (NINTENDO_WII OR PLATFORM_WII)
  target_sources (render PRIVATE g_frame_wii.c)
endif ()
if (PLATFORM_PS4 OR PS4)
  target_sources (render PRIVATE g_frame_ps4.c)
endif ()
if (PLATFORM_PS5 OR PS5)
  target_sources (render PRIVATE g_frame_ps5.c)
endif ()
if (PLATFORM_XBOX360 OR XBOX360)
  target_sources (render PRIVATE g_frame_xbox360.c)
  # xenon-gcc 16 ICE in RTL expand (optabs) when vectorizing this file at -O3 -maltivec.
  set_property (SOURCE g_fade.c APPEND PROPERTY COMPILE_OPTIONS
    -fno-tree-vectorize
    -fno-tree-slp-vectorize)
endif ()
if (PLATFORM_XBOX OR XBOX)
  target_sources (render PRIVATE g_frame_xbox.c)
endif ()

target_link_libraries (
  render
  ${BENNUGD_SDL3_TARGET}
  bgdrtm
  blit
  video
  grbase
)

# Compiled again with the IDE integrations for bgdi-debug.
bennugd_ide_sources (render g_frame.c g_instance.c)
