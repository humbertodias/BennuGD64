include_directories (
  ../../core/include
  ../../core/bgdrtm/include
)

add_library (
  joy
  ${MODULES}
  libjoy.c
  key2joy.c
)

if (EMSCRIPTEN)
  target_sources (joy PRIVATE libjoy_emscripten.c)
endif ()

if (NINTENDO_WII OR PLATFORM_WII)
  target_sources (joy PRIVATE libjoy_wii.c)
endif ()
if (NINTENDO_SWITCH)
  target_sources (joy PRIVATE libjoy_switch.c)
endif ()
if (PLATFORM_PS2 OR PS2)
  target_sources (joy PRIVATE libjoy_ps2.c)
endif () 
if (PLATFORM_PS4 OR PS4)
  target_sources (joy PRIVATE libjoy_ps4.c)
endif ()
if (PLATFORM_PS5 OR PS5)
  target_sources (joy PRIVATE libjoy_ps5.c)
endif ()
if (PLATFORM_XBOX360 OR XBOX360)
  target_sources (joy PRIVATE libjoy_xbox360.c)
endif ()
if (PLATFORM_XBOX OR XBOX)
  target_sources (joy PRIVATE libjoy_xbox.c)
  target_link_libraries (joy Xbox::Nxdk)
endif ()
if (BENNUGD_LIBRETRO)
  target_sources (joy PRIVATE libjoy_libretro.c)
endif ()
if (PLATFORM_ZEEBO OR ZEEBO)
  target_sources (joy PRIVATE libjoy_zeebo.c)
endif ()

target_link_libraries (
  joy
  ${BENNUGD_SDL3_TARGET}
  bgdrtm
)

if (NINTENDO_SWITCH)
  target_link_libraries (key joy)
endif ()
