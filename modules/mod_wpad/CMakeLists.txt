bennugd_module (mod_wpad SOURCES mod_wpad.c LINK bgdcore)

if (NOT BENNUGD_PLATFORM_WII)
  target_link_libraries (mod_wpad ${BENNUGD_SDL3_TARGET})
endif ()
