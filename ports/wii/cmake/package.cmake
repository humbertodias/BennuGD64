include ("${CMAKE_SOURCE_DIR}/ports/shared/cmake/HostDemos.cmake")

find_program (BENNUGD_ELF2DOL elf2dol HINTS "${DEVKITPRO}/tools/bin" REQUIRED)
find_program (BENNUGD_WII_STRIP powerpc-eabi-strip HINTS "${DEVKITPRO}/devkitPPC/bin" REQUIRED)
find_package (Python3 REQUIRED COMPONENTS Interpreter)

set (_wii_dcb_dir "${CMAKE_CURRENT_BINARY_DIR}/wii-demos")
bennugd_compile_demos ("${_wii_dcb_dir}" _wii_dcbs)

set (_wii_assets "${CMAKE_CURRENT_LIST_DIR}/../assets")
set (_wii_package "${CMAKE_CURRENT_BINARY_DIR}/wii-app")
file (READ "${_wii_assets}/meta.xml" _wii_meta)
set_property (DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_wii_assets}/meta.xml")
string (REPLACE "<version>dev</version>" "<version>${BENNUGD_PACKAGE_VERSION}</version>"
  _wii_meta "${_wii_meta}")
if (BENNUGD_NATIVE_PRG)   # a native game: its title, and no main.dcb to put next to it
  string (REGEX REPLACE "<name>[^<]*</name>" "<name>${BENNUGD_TITLE_XML}</name>" _wii_meta "${_wii_meta}")
  string (REGEX REPLACE "<short_description>[^<]*</short_description>"
    "<short_description>${BENNUGD_TITLE_XML}</short_description>" _wii_meta "${_wii_meta}")
  string (REGEX REPLACE "<long_description>[^<]*</long_description>"
    "<long_description>${BENNUGD_TITLE_XML}, made with BennuGD64.</long_description>" _wii_meta "${_wii_meta}")
endif ()
file (GENERATE OUTPUT "${_wii_package}/meta.xml" CONTENT "${_wii_meta}")

set (_wii_padding "${CMAKE_CURRENT_LIST_DIR}/../scripts/pad-wii-dol.py")
set (_wii_dol "${_wii_package}/boot.dol")
add_custom_command (OUTPUT "${_wii_dol}"
  COMMAND "${CMAKE_COMMAND}" -E make_directory "${_wii_package}"
  COMMAND "${BENNUGD_ELF2DOL}" "$<TARGET_FILE:bgdi>" "${_wii_dol}.raw"
  COMMAND "${Python3_EXECUTABLE}" "${_wii_padding}" "${_wii_dol}.raw" "${_wii_dol}.tmp"
  COMMAND "${CMAKE_COMMAND}" -E rename "${_wii_dol}.tmp" "${_wii_dol}"
  COMMAND "${CMAKE_COMMAND}" -E rm -f "${_wii_dol}.raw"
  DEPENDS bgdi "${_wii_padding}" "${BENNUGD_ELF2DOL}"
  COMMENT "Packaging Wii boot.dol"
  VERBATIM
)

# Dolphin can map ELF debug sections over page zero. Strip the release copy.
set (_wii_elf "${_wii_package}/bgdi.elf")
add_custom_command (OUTPUT "${_wii_elf}"
  COMMAND "${CMAKE_COMMAND}" -E make_directory "${_wii_package}"
  COMMAND "${BENNUGD_WII_STRIP}" -g -o "${_wii_elf}" "$<TARGET_FILE:bgdi>"
  DEPENDS bgdi "${BENNUGD_WII_STRIP}"
  COMMENT "Preparing the Wii ELF for Dolphin"
  VERBATIM
)

add_custom_target (wii_package ALL DEPENDS "${_wii_dol}" "${_wii_elf}" ${_wii_dcbs} ${_wii_dcbs_MAIN})

install (PROGRAMS "${_wii_elf}" DESTINATION .)
install (FILES "${_wii_dol}" "${_wii_package}/meta.xml" "${_wii_assets}/key2joy.cfg"
  ${_wii_dcbs} DESTINATION apps/${BENNUGD_PKG_NAME})
bennugd_package_icon (wii.png _wii_icon)   # the Homebrew Channel's icon.png
if (_wii_icon)
  install (FILES "${_wii_icon}" DESTINATION apps/${BENNUGD_PKG_NAME} RENAME icon.png)
endif ()
if (_wii_dcbs_MAIN)   # none for a native game (HostDemos.cmake)
  install (FILES "${_wii_dcbs_MAIN}" DESTINATION apps/${BENNUGD_PKG_NAME} RENAME main.dcb)
endif ()
