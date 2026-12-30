bennugd_module (render
  SOURCES
    librender.c g_fade.c g_frame.c g_stats.c g_instance.c g_object.c g_rects.c g_screen.c
    scaler_hq2x.c scaler_normal.c scaler_scale2x.c scaler_scanline.c
  PLATFORM_SOURCES g_frame
  LINK ${BENNUGD_SDL3_TARGET} bgdcore blit video grbase
  IDE_SOURCES g_frame.c g_instance.c)

target_compile_definitions (render PRIVATE __LIBRENDER)

if (BENNUGD_PLATFORM_XBOX360)
  # xenon-gcc 16 ICE in RTL expand (optabs) when vectorizing this file at -O3 -maltivec.
  set_property (SOURCE g_fade.c APPEND PROPERTY COMPILE_OPTIONS
    -fno-tree-vectorize
    -fno-tree-slp-vectorize)
endif ()
