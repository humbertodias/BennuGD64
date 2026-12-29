# bgdi on Xbox. Included by core/bgdi/src/CMakeLists.txt after it defines bgdi;
# paths without a directory are in core/bgdi/src.

# The libretro core links the platform libraries itself (ports/libretro/src).
if (BENNUGD_LIBRETRO)
  return ()
endif ()

target_link_libraries (
  bgdi
  ${BENNUGD_SDL3_TARGET}
  ${BENNUGD_SDL3_MIXER_TARGET}
  Xbox::Nxdk
)
# The XBE certificate holds the package title (BENNUGD_TITLE): cxbe keeps 40
# characters and writes each byte as one UTF-16 unit, so only ASCII shows right.
if (DEFINED NXDK_DIR AND EXISTS "${NXDK_DIR}/tools/cxbe/cxbe")
  add_custom_command (
    TARGET bgdi POST_BUILD
    COMMAND "${NXDK_DIR}/tools/cxbe/cxbe"
      "-OUT:${CMAKE_CURRENT_BINARY_DIR}/default.xbe"
      "-TITLE:${BENNUGD_TITLE}"
      "$<TARGET_FILE:bgdi>"
    BYPRODUCTS "${CMAKE_CURRENT_BINARY_DIR}/default.xbe"
    COMMENT "Convert bgdi.exe to default.xbe"
    VERBATIM
  )
endif ()
