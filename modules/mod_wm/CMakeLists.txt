bennugd_module (mod_wm
  SOURCES mod_wm.c
  LINK ${BENNUGD_SDL3_TARGET} bgdcore video grbase
  IDE_SOURCES mod_wm.c)
