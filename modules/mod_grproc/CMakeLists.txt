include_directories (
  ../../core/include
  ../../core/bgdrtm/include
  ../librender
  ../libblit
  ../libvideo
  ../libgrbase
  ../libscroll
)

add_library (
  mod_grproc
  ${MODULES}
  mod_grproc.c
) 

target_link_libraries (
  mod_grproc
  bgdrtm
  render
  blit
  video
  grbase
  scroll
)

# Compiled again with the IDE integrations for bgdi-debug.
bennugd_ide_sources (mod_grproc mod_grproc.c)
