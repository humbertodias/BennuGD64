include ("${CMAKE_SOURCE_DIR}/ports/shared/cmake/HostDemos.cmake")

find_program (BENNUGD_EXTRACT_XISO extract-xiso
  HINTS "${NXDK_DIR}/tools/extract-xiso/build" NO_CMAKE_FIND_ROOT_PATH REQUIRED)
set (_xbox_dcb_dir "${CMAKE_CURRENT_BINARY_DIR}/xbox-demos")
bennugd_compile_demos ("${_xbox_dcb_dir}" _xbox_dcbs)
set (_xbox_assets "${CMAKE_CURRENT_LIST_DIR}/../assets")
set (_xbox_tree "${CMAKE_CURRENT_BINARY_DIR}/xbox-disc")
set (_xbox_iso "${CMAKE_CURRENT_BINARY_DIR}/${BENNUGD_PKG_NAME}.iso")
set (_xbox_xbe "$<TARGET_FILE_DIR:bgdi>/default.xbe")
add_custom_command (OUTPUT "${_xbox_iso}"
  COMMAND "${CMAKE_COMMAND}" -E make_directory "${_xbox_tree}"
  COMMAND "${CMAKE_COMMAND}" -E copy "${_xbox_xbe}" "${_xbox_assets}/key2joy.cfg" "${_xbox_tree}"
  COMMAND "${CMAKE_COMMAND}" "-DSRC=${_xbox_dcbs_MAIN}" "-DDST=${_xbox_tree}/main.dcb" -P "${BENNUGD_COPY_OPTIONAL}"
  COMMAND "${CMAKE_COMMAND}" -E rm -f "${_xbox_iso}.tmp"
  COMMAND "${BENNUGD_EXTRACT_XISO}" -q -c "${_xbox_tree}" "${_xbox_iso}.tmp"
  COMMAND "${CMAKE_COMMAND}" -E rename "${_xbox_iso}.tmp" "${_xbox_iso}"
  DEPENDS bgdi ${_xbox_dcbs_MAIN} "${_xbox_assets}/key2joy.cfg"
  VERBATIM
)
add_custom_target (xbox_package ALL DEPENDS "${_xbox_iso}")
install (FILES "${_xbox_iso}" "${_xbox_assets}/key2joy.cfg" DESTINATION .)
install (PROGRAMS "${_xbox_xbe}" DESTINATION .)
if (_xbox_dcbs_MAIN)   # none for a native game (HostDemos.cmake)
  install (FILES "${_xbox_dcbs_MAIN}" DESTINATION . RENAME main.dcb)
endif ()
