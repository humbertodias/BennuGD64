# The fonts are in bgdcore (core/bgdcore/src/gfx/libfont.c): the module keeps its
# exports and loads the system font.
bennugd_module (font
  SOURCES libfont_module.c
  LINK grbase)
