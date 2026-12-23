include_directories (
  ../../core/include
  ../../core/bgdrtm/include
  ../libvideo
  ../libgrbase
)

add_library (
  mod_wm
  ${MODULES}
  mod_wm.c
) 

target_link_libraries (
  mod_wm
  ${BENNUGD_SDL3_TARGET}
  bgdrtm
  video
  grbase
)

# Compiled again with the IDE integrations for bgdi-debug.
bennugd_ide_sources (mod_wm mod_wm.c)
