include_directories (
  ../../core/include
)

add_library (
  grbase
  ${MODULES}
  g_bitmap.c
  g_clear.c
  g_grlib.c
  g_pal.c
  g_blendop.c
  g_conversion.c
  libgrbase.c
  bgd_handles.c
) 

target_link_libraries (
  grbase
)

# Compiled again with the IDE integrations for bgdi-debug.
bennugd_ide_sources (grbase g_grlib.c g_pal.c)
