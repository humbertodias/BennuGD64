set (_key_libraries ${BENNUGD_SDL3_TARGET} bgdcore video)
if (BENNUGD_PLATFORM_XBOX)
  list (APPEND _key_libraries Xbox::Nxdk joy)
elseif (BENNUGD_TARGET_PLATFORM MATCHES "^(ios|ps2|ps3|ps4|ps5|switch|tvos|vita|wii|xbox360|zeebo)$")
  # libkey_<platform>.c maps keys to the pad through libjoy's key2joy.
  list (APPEND _key_libraries joy)
endif ()

bennugd_module (key
  SOURCES libkey.c
  PLATFORM_SOURCES libkey
  LINK ${_key_libraries}
  IDE_SOURCES libkey.c)

# libkey.h includes libjoy.h, also where key does not link joy.
target_include_directories (key PRIVATE ../libjoy)
