set (_key_libraries ${BENNUGD_SDL3_TARGET} bgdrtm video)
if (BENNUGD_PLATFORM_XBOX)
  list (APPEND _key_libraries Xbox::Nxdk joy)
elseif (BENNUGD_TARGET_PLATFORM MATCHES "^(switch|zeebo)$")
  list (APPEND _key_libraries joy)
endif ()

bennugd_module (key
  SOURCES libkey.c
  PLATFORM_SOURCES libkey
  LINK ${_key_libraries}
  IDE_SOURCES libkey.c)

# libkey.h includes libjoy.h, also where key does not link joy.
target_include_directories (key PRIVATE ../libjoy)
