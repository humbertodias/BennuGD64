include ("${CMAKE_SOURCE_DIR}/ports/shared/cmake/HostDemos.cmake")

find_program (BENNUGD_MKDCDISC mkdcdisc HINTS /opt/toolchains/dc/bin
  NO_CMAKE_FIND_ROOT_PATH REQUIRED)

set (_dreamcast_dcb_dir "${CMAKE_CURRENT_BINARY_DIR}/dreamcast-demos")
bennugd_compile_demos ("${_dreamcast_dcb_dir}" _dreamcast_dcbs)

set (_dreamcast_manifest "${CMAKE_CURRENT_BINARY_DIR}/dreamcast-disc-manifest.txt")
file (GENERATE OUTPUT "${_dreamcast_manifest}" CONTENT "${_dreamcast_dcbs}\n")
set (_dreamcast_disc "${CMAKE_CURRENT_BINARY_DIR}/disc")
# A native game has no demos (HostDemos.cmake): only main.dcb is copied.
set (_dreamcast_copy_demos)
if (_dreamcast_dcbs)
  set (_dreamcast_copy_demos COMMAND "${CMAKE_COMMAND}" -E copy ${_dreamcast_dcbs} "${_dreamcast_disc}")
endif ()
set (_dreamcast_cdi "${CMAKE_CURRENT_BINARY_DIR}/${BENNUGD_PKG_NAME}.cdi")
set (_dreamcast_cdi_tmp "${CMAKE_CURRENT_BINARY_DIR}/${BENNUGD_PKG_NAME}.tmp.cdi")
add_custom_command (OUTPUT "${_dreamcast_cdi}"
  COMMAND "${CMAKE_COMMAND}" -E rm -rf "${_dreamcast_disc}"
  COMMAND "${CMAKE_COMMAND}" -E make_directory "${_dreamcast_disc}"
  ${_dreamcast_copy_demos}
  COMMAND "${CMAKE_COMMAND}" "-DSRC=${_dreamcast_dcbs_MAIN}" "-DDST=${_dreamcast_disc}/main.dcb" -P "${BENNUGD_COPY_OPTIONAL}"
  COMMAND "${BENNUGD_MKDCDISC}" -n "${BENNUGD_TITLE}" -a BennuGD64 -N
    -e "$<TARGET_FILE:bgdi>" -D "${_dreamcast_disc}" -o "${_dreamcast_cdi_tmp}"
  COMMAND "${CMAKE_COMMAND}" -E rename "${_dreamcast_cdi_tmp}" "${_dreamcast_cdi}"
  DEPENDS bgdi ${_dreamcast_dcbs} ${_dreamcast_dcbs_MAIN} "${_dreamcast_manifest}" "${BENNUGD_MKDCDISC}"
  COMMENT "Packaging ${BENNUGD_PKG_NAME}.cdi"
  VERBATIM
)
add_custom_target (dreamcast_cdi ALL DEPENDS "${_dreamcast_cdi}")

install (FILES "${_dreamcast_cdi}" ${_dreamcast_dcbs} DESTINATION .)
if (_dreamcast_dcbs_MAIN)   # none for a native game (HostDemos.cmake)
  install (FILES "${_dreamcast_dcbs_MAIN}" DESTINATION . RENAME main.dcb)
endif ()
