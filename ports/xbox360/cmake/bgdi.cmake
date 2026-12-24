# bgdi on Xbox 360. Included by core/bgdi/src/CMakeLists.txt after it defines bgdi;
# paths without a directory are in core/bgdi/src.

# The libretro core links the platform libraries itself (ports/libretro/src).
if (BENNUGD_LIBRETRO)
  return ()
endif ()

target_link_libraries (
  bgdi
  ${BENNUGD_SDL3_TARGET}
  ${BENNUGD_SDL3_MIXER_TARGET}
  "-Wl,--start-group"
  Xbox360::Fat
  Xbox360::Xenon
  m
  "-Wl,--end-group"
)
add_custom_command (
  TARGET bgdi POST_BUILD
  COMMAND "${CMAKE_OBJCOPY}" -O elf32-powerpc --adjust-vma 0x80000000
    "$<TARGET_FILE:bgdi>" "${CMAKE_CURRENT_BINARY_DIR}/bgdi.elf32"
  COMMAND "${CMAKE_STRIP}" "${CMAKE_CURRENT_BINARY_DIR}/bgdi.elf32"
  BYPRODUCTS "${CMAKE_CURRENT_BINARY_DIR}/bgdi.elf32"
  COMMENT "Convert bgdi to a XeLL-loadable Xbox 360 ELF32"
)
