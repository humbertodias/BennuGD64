# bgdi on PS2. Included by core/bgdi/src/CMakeLists.txt after it defines bgdi;
# paths without a directory are in core/bgdi/src.

# The USB drivers are embedded in the ELF.
set (_ps2sdk "$ENV{PS2SDK}")
if (NOT _ps2sdk)
  set (_ps2sdk "$ENV{PS2DEV}/ps2sdk")
endif ()
set (_bin2c "")
foreach ( _cand "${_ps2sdk}/bin/bin2c" "$ENV{PS2DEV}/bin/bin2c")
  if (EXISTS "${_cand}")
    set (_bin2c "${_cand}")
    break ()
  endif ()
endforeach ()
if (_bin2c STREQUAL "")
  message (FATAL_ERROR "bin2c not found (need USB IRX embedding)")
endif ()
set (_usbd "")
set (_usbmass "")
foreach ( _cand
    "${_ps2sdk}/iop/irx/usbd.irx"
    "${_ps2sdk}/ee/lib/usbd.irx"
)
  if (EXISTS "${_cand}")
    set (_usbd "${_cand}")
    break ()
  endif ()
endforeach ()
foreach ( _cand
    "${_ps2sdk}/iop/irx/usbhdfsd.irx"
    "${_ps2sdk}/ee/lib/usbhdfsd.irx"
)
  if (EXISTS "${_cand}")
    set (_usbmass "${_cand}")
    break ()
  endif ()
endforeach ()
if (_usbd STREQUAL "" OR _usbmass STREQUAL "")
  message (FATAL_ERROR "usbd.irx / usbhdfsd.irx not found under ${_ps2sdk}")
endif ()
add_custom_command (
  OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/usbd_irx.c"
  COMMAND "${_bin2c}" "${_usbd}" "${CMAKE_CURRENT_BINARY_DIR}/usbd_irx.c" usbd_irx
  DEPENDS "${_usbd}"
)
add_custom_command (
  OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/usb_mass_irx.c"
  COMMAND "${_bin2c}" "${_usbmass}" "${CMAKE_CURRENT_BINARY_DIR}/usb_mass_irx.c" usb_mass_irx
  DEPENDS "${_usbmass}"
)
target_sources (bgdi PRIVATE
  "${CMAKE_CURRENT_BINARY_DIR}/usbd_irx.c"
  "${CMAKE_CURRENT_BINARY_DIR}/usb_mass_irx.c"
)
set_source_files_properties (
  "${CMAKE_CURRENT_BINARY_DIR}/usbd_irx.c"
  "${CMAKE_CURRENT_BINARY_DIR}/usb_mass_irx.c"
  PROPERTIES GENERATED TRUE
)

# The libretro core links the platform libraries itself (ports/libretro/src).
if (BENNUGD_LIBRETRO)
  return ()
endif ()

target_link_libraries (
  bgdi
  ${BENNUGD_SDL3_TARGET}
  ${BENNUGD_SDL3_MIXER_TARGET}
  "-Wl,--start-group"
  gskit
  dmakit
  patches
  pad
  audsrv
  cdvd
  -ldebug
  ps2_drivers
  m
  "-Wl,--end-group"
)
