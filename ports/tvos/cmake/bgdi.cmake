# bgdi on tvOS. Included by core/bgdi/src/CMakeLists.txt after it defines bgdi;
# paths without a directory are in core/bgdi/src.

# The libretro core links the platform libraries itself (ports/libretro/src).
if (BENNUGD_LIBRETRO)
  return ()
endif ()

target_link_libraries (
  bgdi
  ${BENNUGD_SDL3_TARGET}
  ${BENNUGD_SDL3_MIXER_TARGET}
)

include ("${CMAKE_SOURCE_DIR}/ports/shared/cmake/AppleBundle.cmake")
bennugd_apple_bundle (bgdi
  ASSETS "${CMAKE_SOURCE_DIR}/ports/tvos/assets"
  PLATFORM AppleTVOS
  SIMULATOR_PLATFORM AppleTVSimulator
  DEVICE_FAMILY 3
)
