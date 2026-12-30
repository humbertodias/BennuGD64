bennugd_module (mod_flic
  SOURCES mod_flic.c
  LINK ${BENNUGD_SDL3_TARGET} bgdcore render blit grbase
  IDE_SOURCES mod_flic.c)
