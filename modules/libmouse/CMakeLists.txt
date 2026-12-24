bennugd_module (mouse
  SOURCES libmouse.c
  PLATFORM_SOURCES libmouse
  LINK ${BENNUGD_SDL3_TARGET} bgdrtm draw render blit video grbase)
