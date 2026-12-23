include_directories (
  ../../core/include
  ../librender
  ../libblit
  ../libgrbase
)

add_library (
  mod_flic
  ${MODULES}
  mod_flic.c
) 

target_link_libraries (
  mod_flic
  ${BENNUGD_SDL3_TARGET}
  bgdrtm
  render
  blit
  grbase
)

# Compiled again with the IDE integrations for bgdi-debug.
bennugd_ide_sources (mod_flic mod_flic.c)
