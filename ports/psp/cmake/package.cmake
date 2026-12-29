include ("${CMAKE_SOURCE_DIR}/ports/shared/cmake/HostDemos.cmake")

find_program (BENNUGD_PSP_FIXUP_IMPORTS psp-fixup-imports HINTS "${PSPDEV}/bin"
  NO_CMAKE_FIND_ROOT_PATH REQUIRED)
find_program (BENNUGD_MKSFOEX mksfoex HINTS "${PSPDEV}/bin"
  NO_CMAKE_FIND_ROOT_PATH REQUIRED)
find_program (BENNUGD_PACK_PBP pack-pbp HINTS "${PSPDEV}/bin"
  NO_CMAKE_FIND_ROOT_PATH REQUIRED)

set (_psp_dcb_dir "${CMAKE_CURRENT_BINARY_DIR}/psp-demos")
bennugd_compile_demos ("${_psp_dcb_dir}" _psp_dcbs)

set (_psp_app "${CMAKE_CURRENT_BINARY_DIR}/psp-app")
set (_psp_elf "${_psp_app}/bgdi.elf")
set (_psp_sfo "${_psp_app}/PARAM.SFO")
set (_psp_pbp "${_psp_app}/EBOOT.PBP")
bennugd_package_icon (psp.png _psp_icon)   # ICON0.PNG, else none
set (_psp_icon0 NULL)
if (_psp_icon)
  set (_psp_icon0 "${_psp_icon}")
endif ()
add_custom_command (OUTPUT "${_psp_pbp}"
  BYPRODUCTS "${_psp_elf}" "${_psp_sfo}"
  COMMAND "${CMAKE_COMMAND}" -E make_directory "${_psp_app}"
  COMMAND "${CMAKE_COMMAND}" -E copy "$<TARGET_FILE:bgdi>" "${_psp_elf}"
  COMMAND "${BENNUGD_PSP_FIXUP_IMPORTS}" "${_psp_elf}"
  COMMAND "${BENNUGD_MKSFOEX}" -d MEMSIZE=1 -s "APP_VER=1.0" "${BENNUGD_TITLE}" "${_psp_sfo}"
  COMMAND "${BENNUGD_PACK_PBP}" "${_psp_pbp}.tmp" "${_psp_sfo}"
    "${_psp_icon0}" NULL NULL NULL NULL "${_psp_elf}" NULL
  COMMAND "${CMAKE_COMMAND}" -E rename "${_psp_pbp}.tmp" "${_psp_pbp}"
  DEPENDS bgdi "${BENNUGD_PSP_FIXUP_IMPORTS}" "${BENNUGD_MKSFOEX}" "${BENNUGD_PACK_PBP}" ${_psp_icon}
  COMMENT "Packaging PSP EBOOT.PBP"
  VERBATIM
)
add_custom_target (psp_package ALL DEPENDS "${_psp_pbp}" ${_psp_dcbs} ${_psp_dcbs_MAIN})

install (PROGRAMS "${_psp_elf}" DESTINATION .)
install (FILES "${_psp_pbp}" "${_psp_sfo}" ${_psp_dcbs} DESTINATION .)
if (_psp_dcbs_MAIN)   # none for a native game (HostDemos.cmake)
  install (FILES "${_psp_dcbs_MAIN}" DESTINATION . RENAME main.dcb)
endif ()
