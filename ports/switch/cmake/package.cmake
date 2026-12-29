include ("${CMAKE_SOURCE_DIR}/ports/shared/cmake/HostDemos.cmake")

find_program (BENNUGD_NACPTOOL nacptool REQUIRED)
find_program (BENNUGD_ELF2NRO elf2nro REQUIRED)

set (_switch_dcb_dir "${CMAKE_CURRENT_BINARY_DIR}/switch-demos")
bennugd_compile_demos ("${_switch_dcb_dir}" _switch_dcbs)

set (_switch_manifest "${CMAKE_CURRENT_BINARY_DIR}/switch-romfs-manifest.txt")
file (GENERATE OUTPUT "${_switch_manifest}"
  CONTENT "${BENNUGD_PACKAGE_VERSION}\n${_switch_dcbs}\n")
set (_switch_assets "${CMAKE_CURRENT_LIST_DIR}/../assets")
set (_switch_romfs "${CMAKE_CURRENT_BINARY_DIR}/romfs")
# A native game has no demos (HostDemos.cmake): only main.dcb is copied.
set (_switch_copy_demos)
if (_switch_dcbs)
  set (_switch_copy_demos COMMAND "${CMAKE_COMMAND}" -E copy ${_switch_dcbs} "${_switch_romfs}")
endif ()
set (_switch_nacp "${CMAKE_CURRENT_BINARY_DIR}/${BENNUGD_PKG_NAME}.nacp")
set (_switch_nro "${CMAKE_CURRENT_BINARY_DIR}/${BENNUGD_PKG_NAME}.nro")
set (_switch_nro_tmp "${CMAKE_CURRENT_BINARY_DIR}/${BENNUGD_PKG_NAME}.tmp.nro")
bennugd_package_icon (switch.jpg _switch_icon)
if (NOT _switch_icon)
  set (_switch_icon "${DEVKITPRO}/libnx/default_icon.jpg")
endif ()
set (_switch_icon_args)
if (EXISTS "${_switch_icon}")
  set (_switch_icon_args "--icon=${_switch_icon}")
else ()
  set (_switch_icon "")
endif ()
add_custom_command (OUTPUT "${_switch_nro}"
  BYPRODUCTS "${_switch_nacp}"
  COMMAND "${CMAKE_COMMAND}" -E remove_directory "${_switch_romfs}"
  COMMAND "${CMAKE_COMMAND}" -E make_directory "${_switch_romfs}"
  ${_switch_copy_demos}
  COMMAND "${CMAKE_COMMAND}" "-DSRC=${_switch_dcbs_MAIN}" "-DDST=${_switch_romfs}/main.dcb" -P "${BENNUGD_COPY_OPTIONAL}"
  COMMAND "${CMAKE_COMMAND}" -E copy "${_switch_assets}/key2joy.cfg" "${_switch_romfs}"
  COMMAND "${BENNUGD_NACPTOOL}" --create "${BENNUGD_TITLE}" BennuGD64 "${BENNUGD_PACKAGE_VERSION}" "${_switch_nacp}"
  COMMAND "${BENNUGD_ELF2NRO}" "$<TARGET_FILE:bgdi>" "${_switch_nro_tmp}"
    "--nacp=${_switch_nacp}" "--romfsdir=${_switch_romfs}" ${_switch_icon_args}
  COMMAND "${CMAKE_COMMAND}" -E rename "${_switch_nro_tmp}" "${_switch_nro}"
  DEPENDS bgdi ${_switch_dcbs} ${_switch_dcbs_MAIN} "${_switch_assets}/key2joy.cfg" "${_switch_manifest}"
    "${BENNUGD_NACPTOOL}" "${BENNUGD_ELF2NRO}" ${_switch_icon}
  COMMENT "Packaging ${BENNUGD_PKG_NAME}.nro"
  VERBATIM
)
add_custom_target (switch_nro ALL DEPENDS "${_switch_nro}")

install (FILES "${_switch_nro}" "${_switch_assets}/key2joy.cfg"
  "${CMAKE_CURRENT_LIST_DIR}/../scripts/repack.py" DESTINATION .)
