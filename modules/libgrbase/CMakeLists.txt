# The bitmaps library is in bgdcore (core/bgdcore/src/gfx): the module keeps its
# exports and the ALPHA_STEPS global. g_grlib.c and g_pal.c change with the IDE
# integrations: their copies for bgdi-debug compile here.
bennugd_module (grbase
  SOURCES libgrbase.c
  LINK bgdcore
  IDE_SOURCES ../../core/bgdcore/src/gfx/g_grlib.c ../../core/bgdcore/src/gfx/g_pal.c)
