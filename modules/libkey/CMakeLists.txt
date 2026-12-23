include_directories (
  ../../core/include
  ../libvideo
  ../libjoy
)

if (PLATFORM_XBOX OR XBOX OR PLATFORM_ZEEBO OR ZEEBO)
  include_directories (../libjoy)
endif ()

add_library (
  key
  ${MODULES}
  libkey.c
)

if (PLATFORM_PSP OR PSP)
  target_sources (key PRIVATE libkey_psp.c)
endif ()
if (PLATFORM_VITA OR VITA)
  target_sources (key PRIVATE libkey_vita.c)
endif ()
if (CMAKE_SYSTEM_NAME STREQUAL "tvOS")
  target_sources (key PRIVATE libkey_tvos.c)
endif ()
if (CMAKE_SYSTEM_NAME STREQUAL "iOS")
  target_sources (key PRIVATE libkey_ios.c)
endif ()
if (PLATFORM_PS2 OR PS2)
  target_sources (key PRIVATE libkey_ps2.c)
endif ()
if (PLATFORM_PS3 OR PS3)
  target_sources (key PRIVATE libkey_ps3.c)
endif ()
if (PLATFORM_PS4 OR PS4)
  target_sources (key PRIVATE libkey_ps4.c)
endif ()
if (PLATFORM_PS5 OR PS5)
  target_sources (key PRIVATE libkey_ps5.c)
endif ()
if (PLATFORM_XBOX360 OR XBOX360)
  target_sources (key PRIVATE libkey_xbox360.c)
endif ()
if (PLATFORM_XBOX OR XBOX)
  target_sources (key PRIVATE libkey_xbox.c)
  target_link_libraries (key Xbox::Nxdk joy)
endif ()
if (PLATFORM_ZEEBO OR ZEEBO)
  target_sources (key PRIVATE libkey_zeebo.c)
  target_link_libraries (key joy)
endif ()
if (EMSCRIPTEN)
  target_sources (key PRIVATE libkey_emscripten.c)
endif ()
if (NINTENDO_WII OR PLATFORM_WII)
  target_sources (key PRIVATE libkey_wii.c)
endif ()
if (NINTENDO_SWITCH)
  target_sources (key PRIVATE libkey_switch.c)
endif ()

target_link_libraries (
  key
  ${BENNUGD_SDL3_TARGET}
  bgdrtm
  video
)

# Compiled again with the IDE integrations for bgdi-debug.
bennugd_ide_sources (key libkey.c)
