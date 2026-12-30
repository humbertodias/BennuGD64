# The primitives are in bgdcore (core/bgdcore/src/gfx/libdraw.c). The module is
# empty: DCBs import it by name (libdraw_module.c).
bennugd_module (draw
  SOURCES libdraw_module.c
  LINK grbase blit)
