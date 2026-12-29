include ("${CMAKE_SOURCE_DIR}/ports/shared/cmake/HostDemos.cmake")

find_program (BENNUGD_PS3_SPRXLINKER sprxlinker HINTS "${PS3DEV}/bin" REQUIRED)
find_program (BENNUGD_PS3_STRIP NAMES powerpc64-ps3-elf-strip ppu-strip
  HINTS "${PS3DEV}/ppu/bin" "${PS3DEV}/bin")
find_program (BENNUGD_PS3_MAKE_SELF make_self_npdrm HINTS "${PS3DEV}/bin" REQUIRED)
find_program (BENNUGD_PS3_SFO NAMES sfo sfo.py HINTS "${PS3DEV}/bin" REQUIRED)
find_program (BENNUGD_PS3_PKG NAMES pkg pkg.py HINTS "${PS3DEV}/bin" REQUIRED)

if (BENNUGD_PS3_SFO MATCHES "\\.py$" OR BENNUGD_PS3_PKG MATCHES "\\.py$")
  find_package (Python3 REQUIRED COMPONENTS Interpreter)
endif ()
set (_ps3_sfo_command "${BENNUGD_PS3_SFO}")
if (BENNUGD_PS3_SFO MATCHES "\\.py$")
  list (PREPEND _ps3_sfo_command "${Python3_EXECUTABLE}")
endif ()
set (_ps3_pkg_command "${BENNUGD_PS3_PKG}")
if (BENNUGD_PS3_PKG MATCHES "\\.py$")
  list (PREPEND _ps3_pkg_command "${Python3_EXECUTABLE}")
endif ()

set (_ps3_dcb_dir "${CMAKE_CURRENT_BINARY_DIR}/ps3-demos")
bennugd_compile_demos ("${_ps3_dcb_dir}" _ps3_dcbs)

set (_ps3_assets "${CMAKE_CURRENT_LIST_DIR}/../assets")
set (_ps3_app "${CMAKE_CURRENT_BINARY_DIR}/ps3-app")
set (_ps3_elf "${_ps3_app}/bgdi.elf")
set (_ps3_stripped "${_ps3_app}/bgdi.stripped.elf")
set (_ps3_strip_script "${CMAKE_CURRENT_LIST_DIR}/strip-elf.cmake")
set (_ps3_eboot "${_ps3_app}/EBOOT.BIN")
set (_ps3_title_id BGD3${BENNUGD_PKG_ID})
set (_ps3_content_id "UP0000-${_ps3_title_id}_00-0000000000000000")
add_custom_command (OUTPUT "${_ps3_elf}" "${_ps3_eboot}"
  BYPRODUCTS "${_ps3_stripped}"
  COMMAND "${CMAKE_COMMAND}" -E make_directory "${_ps3_app}"
  COMMAND "${CMAKE_COMMAND}" -E copy "$<TARGET_FILE:bgdi>" "${_ps3_elf}"
  COMMAND "${BENNUGD_PS3_SPRXLINKER}" "${_ps3_elf}"
  COMMAND "${CMAKE_COMMAND}" "-DSTRIP_TOOL=${BENNUGD_PS3_STRIP}"
    "-DINPUT=${_ps3_elf}" "-DOUTPUT=${_ps3_stripped}" -P "${_ps3_strip_script}"
  COMMAND "${BENNUGD_PS3_MAKE_SELF}" "${_ps3_stripped}" "${_ps3_eboot}" "${_ps3_content_id}"
  DEPENDS bgdi "${_ps3_strip_script}" "${BENNUGD_PS3_SPRXLINKER}" "${BENNUGD_PS3_MAKE_SELF}"
    $<$<BOOL:${BENNUGD_PS3_STRIP}>:${BENNUGD_PS3_STRIP}>
  COMMENT "Preparing the PS3 ELF and EBOOT.BIN"
  VERBATIM
)

set (_ps3_pkg_root "${_ps3_app}/pkg")
set (_ps3_sfo_xml "${_ps3_assets}/sfo.xml")
if (NOT EXISTS "${_ps3_sfo_xml}")
  set (_ps3_sfo_xml "${PS3DEV}/bin/sfo.xml")
endif ()
bennugd_package_icon (ps3.png _ps3_icon)
if (NOT _ps3_icon)
  set (_ps3_icon "${PS3DEV}/bin/ICON0.PNG")
endif ()
set (_ps3_copy_icon)
if (EXISTS "${_ps3_icon}")
  set (_ps3_copy_icon COMMAND "${CMAKE_COMMAND}" -E copy "${_ps3_icon}" "${_ps3_pkg_root}/ICON0.PNG")
else ()
  set (_ps3_icon "")
endif ()

set (_ps3_manifest "${CMAKE_CURRENT_BINARY_DIR}/ps3-package-manifest.txt")
file (GENERATE OUTPUT "${_ps3_manifest}" CONTENT "${_ps3_dcbs}\n${_ps3_icon}\n")
set (_ps3_usrdir "${_ps3_pkg_root}/USRDIR")
set (_ps3_pkg "${_ps3_app}/${BENNUGD_PKG_NAME}.pkg")
set (_ps3_pkg_tmp "${_ps3_app}/${BENNUGD_PKG_NAME}.tmp.pkg")
add_custom_command (OUTPUT "${_ps3_pkg}"
  COMMAND "${CMAKE_COMMAND}" -E rm -rf "${_ps3_pkg_root}"
  COMMAND "${CMAKE_COMMAND}" -E make_directory "${_ps3_usrdir}"
  COMMAND "${_ps3_sfo_command}" --title "${BENNUGD_TITLE}" --appid "${_ps3_title_id}"
    -f "${_ps3_sfo_xml}" "${_ps3_pkg_root}/PARAM.SFO"
  COMMAND "${CMAKE_COMMAND}" -E copy "${_ps3_eboot}" "${_ps3_assets}/key2joy.cfg"
    ${_ps3_dcbs} "${_ps3_usrdir}"
  COMMAND "${CMAKE_COMMAND}" "-DSRC=${_ps3_dcbs_MAIN}" "-DDST=${_ps3_usrdir}/main.dcb" -P "${BENNUGD_COPY_OPTIONAL}"
  ${_ps3_copy_icon}
  COMMAND "${CMAKE_COMMAND}" -E rm -f "${_ps3_pkg_tmp}"
  COMMAND "${_ps3_pkg_command}" --contentid "${_ps3_content_id}" "${_ps3_pkg_root}/" "${_ps3_pkg_tmp}"
  COMMAND "${CMAKE_COMMAND}" -E rename "${_ps3_pkg_tmp}" "${_ps3_pkg}"
  DEPENDS "${_ps3_eboot}" "${_ps3_sfo_xml}" "${_ps3_assets}/key2joy.cfg" ${_ps3_icon}
    ${_ps3_dcbs} ${_ps3_dcbs_MAIN} "${_ps3_manifest}" ${_ps3_sfo_command} ${_ps3_pkg_command}
  COMMENT "Packaging ${BENNUGD_PKG_NAME}.pkg"
  VERBATIM
  COMMAND_EXPAND_LISTS
)
add_custom_target (ps3_package ALL DEPENDS "${_ps3_pkg}")

install (PROGRAMS "${_ps3_elf}" DESTINATION .)
install (FILES "${_ps3_pkg}" "${_ps3_eboot}" DESTINATION .)
if (_ps3_dcbs_MAIN)   # none for a native game (HostDemos.cmake)
  install (FILES "${_ps3_dcbs_MAIN}" DESTINATION . RENAME main.dcb)
endif ()
