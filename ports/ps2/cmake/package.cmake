include ("${CMAKE_SOURCE_DIR}/ports/shared/cmake/HostDemos.cmake")

find_program (BENNUGD_PS2_MKISO NAMES xorrisofs mkisofs genisoimage
  NO_CMAKE_FIND_ROOT_PATH)
set (_ps2_iso_tool "${BENNUGD_PS2_MKISO}")
set (_ps2_xorriso OFF)
if (NOT BENNUGD_PS2_MKISO)
  find_program (BENNUGD_PS2_XORRISO xorriso NO_CMAKE_FIND_ROOT_PATH REQUIRED)
  set (_ps2_iso_tool "${BENNUGD_PS2_XORRISO}")
  set (_ps2_xorriso ON)
endif ()

set (_ps2_dcb_dir "${CMAKE_CURRENT_BINARY_DIR}/ps2-demos")
bennugd_compile_demos ("${_ps2_dcb_dir}" _ps2_dcbs)

set (_ps2_assets "${CMAKE_CURRENT_LIST_DIR}/../assets")
set (_ps2_app "${CMAKE_CURRENT_BINARY_DIR}/ps2-app")
set (_ps2_elf "${_ps2_app}/bgdi.elf")
find_program (BENNUGD_PS2_STRIP NAMES mips64r5900el-ps2-elf-strip ee-strip
  HINTS "${PS2DEV}/ee/bin" NO_CMAKE_FIND_ROOT_PATH)
if (BENNUGD_PS2_STRIP)
  set (_ps2_prepare_elf "${BENNUGD_PS2_STRIP}" -o "${_ps2_elf}" "$<TARGET_FILE:bgdi>")
  set (_ps2_elf_tool "${BENNUGD_PS2_STRIP}")
else ()
  set (_ps2_prepare_elf "${CMAKE_COMMAND}" -E copy "$<TARGET_FILE:bgdi>" "${_ps2_elf}")
  set (_ps2_elf_tool "${CMAKE_COMMAND}")
endif ()
add_custom_command (OUTPUT "${_ps2_elf}"
  COMMAND "${CMAKE_COMMAND}" -E make_directory "${_ps2_app}"
  COMMAND ${_ps2_prepare_elf}
  DEPENDS bgdi "${_ps2_elf_tool}"
  COMMENT "Preparing the PS2 ELF"
  VERBATIM
)

set (_ps2_disc "${CMAKE_CURRENT_BINARY_DIR}/disc")
# The disc's volume ID is the package name in ISO 9660 d-characters (A-Z, 0-9,
# _; 32 at most), its application ID the title in printable ASCII.
string (TOUPPER "${BENNUGD_PKG_NAME}" _ps2_volume)
string (REGEX REPLACE "[^A-Z0-9_]" "_" _ps2_volume "${_ps2_volume}")
string (SUBSTRING "${_ps2_volume}" 0 32 _ps2_volume)
string (REGEX REPLACE "[^ -~]" "_" _ps2_application "${BENNUGD_TITLE}")
string (SUBSTRING "${_ps2_application}" 0 128 _ps2_application)
set (_ps2_iso "${_ps2_app}/${BENNUGD_PKG_NAME}.iso")
set (_ps2_make_iso "${CMAKE_CURRENT_LIST_DIR}/make-iso.cmake")
add_custom_command (OUTPUT "${_ps2_iso}"
  COMMAND "${CMAKE_COMMAND}" -E rm -rf "${_ps2_disc}"
  COMMAND "${CMAKE_COMMAND}" -E make_directory "${_ps2_disc}"
  COMMAND "${CMAKE_COMMAND}" -E copy "${_ps2_assets}/SYSTEM.CNF" "${_ps2_disc}"
  COMMAND "${CMAKE_COMMAND}" -E copy "${_ps2_elf}" "${_ps2_disc}/BGDI.ELF"
  COMMAND "${CMAKE_COMMAND}" "-DSRC=${_ps2_dcbs_MAIN}" "-DDST=${_ps2_disc}/MAIN.DCB" -P "${BENNUGD_COPY_OPTIONAL}"
  COMMAND "${CMAKE_COMMAND}" -E copy "${_ps2_assets}/key2joy.cfg" "${_ps2_disc}/KEY2JOY.CFG"
  COMMAND "${CMAKE_COMMAND}" "-DISO_TOOL=${_ps2_iso_tool}" "-DISO_XORRISO=${_ps2_xorriso}"
    "-DISO_ROOT=${_ps2_disc}" "-DISO_OUTPUT=${_ps2_iso}"
    "-DISO_VOLUME=${_ps2_volume}" "-DISO_APPLICATION=${_ps2_application}" -P "${_ps2_make_iso}"
  DEPENDS "${_ps2_elf}" ${_ps2_dcbs_MAIN} "${_ps2_assets}/SYSTEM.CNF"
    "${_ps2_assets}/key2joy.cfg" "${_ps2_make_iso}" "${_ps2_iso_tool}"
  COMMENT "Packaging ${BENNUGD_PKG_NAME}.iso"
  VERBATIM
)
add_custom_target (ps2_package ALL DEPENDS "${_ps2_iso}" ${_ps2_dcbs} ${_ps2_dcbs_MAIN})

install (PROGRAMS "${_ps2_elf}" DESTINATION .)
install (FILES "${_ps2_iso}" "${_ps2_assets}/SYSTEM.CNF" "${_ps2_assets}/key2joy.cfg"
  ${_ps2_dcbs} DESTINATION .)
if (_ps2_dcbs_MAIN)   # none for a native game (HostDemos.cmake)
  install (FILES "${_ps2_dcbs_MAIN}" DESTINATION . RENAME main.dcb)
endif ()
