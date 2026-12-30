bennugd_module (mod_map
  SOURCES file_pcx.c file_png.c file_map.c file_pal.c file_fpg.c file_fnt.c mod_map.c
  PLATFORM_SOURCES file_fpg
  LINK PNG::PNG ${BENNUGD_SDL3_TARGET} bgload bgdcore render font blit video grbase
  IDE_SOURCES mod_map.c)
