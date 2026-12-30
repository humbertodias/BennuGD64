bennugd_module (mod_debug
  SOURCES mod_debug.c systexts.c
  PLATFORM_SOURCES mod_debug
  LINK key render grbase ${BENNUGD_SDL3_TARGET} bgdcore)
