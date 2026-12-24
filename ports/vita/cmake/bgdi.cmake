# bgdi on PS Vita. Included by core/bgdi/src/CMakeLists.txt after it defines bgdi;
# paths without a directory are in core/bgdi/src.

# The libretro core links the platform libraries itself (ports/libretro/src).
if (BENNUGD_LIBRETRO)
  return ()
endif ()

target_link_libraries (
  bgdi
  ${BENNUGD_SDL3_TARGET}
  ${BENNUGD_SDL3_MIXER_TARGET}
  ScePower_stub
  SceCtrl_stub
  m
)
if (COMMAND vita_create_self AND NOT BENNUGD_VITA_PACKAGE)
  vita_create_self (bgdi.self bgdi UNSAFE)
  vita_create_vpk (bennugd64.vpk BGDV00001 bgdi.self
    VERSION 01.00
    NAME BennuGD64
  )
endif ()
