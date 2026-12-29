include ("${CMAKE_SOURCE_DIR}/ports/shared/cmake/HostDemos.cmake")
find_program (BENNUGD_MKSQUASHFS mksquashfs REQUIRED)
set (_pandora_dcb_dir "${CMAKE_CURRENT_BINARY_DIR}/pandora-demos")
bennugd_compile_demos ("${_pandora_dcb_dir}" _pandora_dcbs)
set (_pandora_xml_in "${CMAKE_CURRENT_LIST_DIR}/../assets/PXML.xml")
set (_pandora_xml "${CMAKE_CURRENT_BINARY_DIR}/pandora-xml/PXML.xml")
file (READ "${_pandora_xml_in}" _pandora_meta)
set_property (DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_pandora_xml_in}")
if (BENNUGD_NATIVE_PRG)   # a native game: its name, title, and no main.dcb to put next to it
  string (REPLACE "\"bennugd64\"" "\"${BENNUGD_PKG_NAME}\"" _pandora_meta "${_pandora_meta}")
  string (REGEX REPLACE "<title lang=\"en_US\">[^<]*</title>"
    "<title lang=\"en_US\">${BENNUGD_TITLE_XML}</title>" _pandora_meta "${_pandora_meta}")
  string (REGEX REPLACE "<description lang=\"en_US\">[^<]*</description>"
    "<description lang=\"en_US\">${BENNUGD_TITLE_XML}, made with BennuGD64.</description>"
    _pandora_meta "${_pandora_meta}")
endif ()
set (_pandora_tree "${CMAKE_CURRENT_BINARY_DIR}/pandora-app")
bennugd_package_icon (pandora.png _pandora_icon)
set (_pandora_copy_icon)
if (_pandora_icon)
  string (REPLACE "    <clockspeed" "    <icon src=\"icon.png\"/>\n    <clockspeed" _pandora_meta "${_pandora_meta}")
  set (_pandora_copy_icon COMMAND "${CMAKE_COMMAND}" -E copy "${_pandora_icon}" "${_pandora_tree}/icon.png")
endif ()
file (GENERATE OUTPUT "${_pandora_xml}" CONTENT "${_pandora_meta}")
set (_pandora_pnd "${CMAKE_CURRENT_BINARY_DIR}/${BENNUGD_PKG_NAME}.pnd")
file (GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/pandora-demos.txt" CONTENT "${_pandora_dcbs}\n")
add_custom_command (OUTPUT "${_pandora_pnd}"
  COMMAND "${CMAKE_COMMAND}" -E rm -rf "${_pandora_tree}"
  COMMAND "${CMAKE_COMMAND}" -E make_directory "${_pandora_tree}"
  COMMAND "${CMAKE_COMMAND}" -E copy "$<TARGET_FILE:bgdi>" "${_pandora_xml}" ${_pandora_dcbs} "${_pandora_tree}"
  COMMAND "${CMAKE_COMMAND}" "-DSRC=${_pandora_dcbs_MAIN}" "-DDST=${_pandora_tree}/main.dcb" -P "${BENNUGD_COPY_OPTIONAL}"
  ${_pandora_copy_icon}
  COMMAND "${BENNUGD_MKSQUASHFS}" "${_pandora_tree}" "${_pandora_pnd}.tmp" -all-root -noappend -no-xattrs
  COMMAND "${CMAKE_COMMAND}" -E rename "${_pandora_pnd}.tmp" "${_pandora_pnd}"
  DEPENDS bgdi ${_pandora_dcbs} ${_pandora_dcbs_MAIN} "${_pandora_xml}" ${_pandora_icon} "${CMAKE_CURRENT_BINARY_DIR}/pandora-demos.txt"
  VERBATIM
)
add_custom_target (pandora_package ALL DEPENDS "${_pandora_pnd}")
install (FILES "${_pandora_pnd}" "${_pandora_xml}" ${_pandora_dcbs} DESTINATION .)
if (_pandora_dcbs_MAIN)   # none for a native game (HostDemos.cmake)
  install (FILES "${_pandora_dcbs_MAIN}" DESTINATION . RENAME main.dcb)
endif ()
