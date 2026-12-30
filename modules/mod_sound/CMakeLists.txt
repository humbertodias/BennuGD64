bennugd_module (mod_sound
  SOURCES mod_sound.c
  PLATFORM_SOURCES mod_sound
  LINK ${BENNUGD_SDL3_TARGET} bgload bgdcore grbase ${BENNUGD_SDL3_MIXER_TARGET}
  IDE_SOURCES mod_sound.c)
