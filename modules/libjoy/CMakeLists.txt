bennugd_module (joy
  SOURCES libjoy.c key2joy.c
  PLATFORM_SOURCES libjoy
  LINK ${BENNUGD_SDL3_TARGET} bgdrtm)

if (BENNUGD_PLATFORM_XBOX)
  target_link_libraries (joy Xbox::Nxdk)
endif ()
