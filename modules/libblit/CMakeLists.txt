# The blits are in bgdcore (core/bgdcore/src/gfx, with g_blit_<platform>.c):
# the module keeps its exports.
bennugd_module (blit
  SOURCES libblit.c
  LINK bgdcore grbase)
