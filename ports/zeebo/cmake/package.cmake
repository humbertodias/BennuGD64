include ("${CMAKE_SOURCE_DIR}/ports/shared/cmake/HostDemos.cmake")
find_program (BENNUGD_WINE wine NO_CMAKE_FIND_ROOT_PATH REQUIRED)
set (_zeebo_dcb_dir "${CMAKE_CURRENT_BINARY_DIR}/zeebo-demos")
bennugd_compile_demos ("${_zeebo_dcb_dir}" _zeebo_dcbs)
set (_zeebo_assets "${CMAKE_CURRENT_LIST_DIR}/../assets")
set (_zeebo_prepare "${CMAKE_CURRENT_LIST_DIR}/../scripts/zeebo-elf2mod-prep.py")
set (_zeebo_elf2mod "${ZEEBO_BREW_TOOLSET}/bin/elf2mod.exe")
set (_zeebo_elf "${CMAKE_CURRENT_BINARY_DIR}/bgdi.modin.elf")
set (_zeebo_mod "${CMAKE_CURRENT_BINARY_DIR}/bgdi.mod")
set (_zeebo_mod_tmp "${CMAKE_CURRENT_BINARY_DIR}/bgdi.tmp.mod")
set (_zeebo_wine_prefix "${CMAKE_CURRENT_BINARY_DIR}/wine-prefix")

set_property (TARGET bgdi APPEND PROPERTY LINK_DEPENDS "${ZEEBO_ELF2MOD_X}")
add_custom_command (OUTPUT "${_zeebo_mod}"
  COMMAND "${Python3_EXECUTABLE}" "${_zeebo_prepare}" "$<TARGET_FILE:bgdi>" "${_zeebo_elf}"
  COMMAND "${CMAKE_COMMAND}" -E rm -f "${_zeebo_mod_tmp}"
  COMMAND "${CMAKE_COMMAND}" -E make_directory "${_zeebo_wine_prefix}"
  COMMAND "${CMAKE_COMMAND}" -E env "WINEPREFIX=${_zeebo_wine_prefix}" WINEDEBUG=-all
    "${BENNUGD_WINE}" "${_zeebo_elf2mod}"
    -output "${_zeebo_mod_tmp}" "${_zeebo_elf}"
  COMMAND "${CMAKE_COMMAND}" -E rename "${_zeebo_mod_tmp}" "${_zeebo_mod}"
  DEPENDS bgdi "${_zeebo_prepare}" "${_zeebo_elf2mod}"
  VERBATIM
)
# The .mif names the applet: the package's title (a native game's), or
# BennuGD64 as in the prebuilt one.
set (_zeebo_mif "${_zeebo_assets}/bgdi.mif")
if (NOT BENNUGD_PACKAGE_TITLE STREQUAL "")
  set (_zeebo_mif_title "${CMAKE_CURRENT_LIST_DIR}/../scripts/zeebo-mif-title.py")
  set (_zeebo_mif "${CMAKE_CURRENT_BINARY_DIR}/zeebo-mif/bgdi.mif")
  add_custom_command (OUTPUT "${_zeebo_mif}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/zeebo-mif"
    COMMAND "${Python3_EXECUTABLE}" "${_zeebo_mif_title}" "${_zeebo_assets}/bgdi.mif"
      "${_zeebo_mif}" "${BENNUGD_PACKAGE_TITLE}"
    DEPENDS "${_zeebo_mif_title}" "${_zeebo_assets}/bgdi.mif"
    VERBATIM
  )
endif ()
add_custom_target (zeebo_package ALL DEPENDS "${_zeebo_mod}" "${_zeebo_mif}" ${_zeebo_dcbs} ${_zeebo_dcbs_MAIN})

if (_zeebo_dcbs)   # none for a native game (HostDemos.cmake)
  install (FILES ${_zeebo_dcbs} DESTINATION .)
endif ()
if (_zeebo_dcbs_MAIN)   # none for a native game (HostDemos.cmake)
  install (FILES "${_zeebo_dcbs_MAIN}" DESTINATION . RENAME main.dcb)
endif ()
if (_zeebo_dcbs_MAIN)   # none for a native game (HostDemos.cmake)
  install (FILES "${_zeebo_dcbs_MAIN}" DESTINATION mod/bgdi RENAME main.dcb)
endif ()
install (FILES "${_zeebo_mif}" DESTINATION mif)
install (FILES "${_zeebo_mod}" "${_zeebo_assets}/key2joy.cfg" DESTINATION mod/bgdi)
install (DIRECTORY DESTINATION mod/bgdi/udata)
