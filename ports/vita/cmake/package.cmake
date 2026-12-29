include ("${CMAKE_SOURCE_DIR}/ports/shared/cmake/HostDemos.cmake")

find_program (BENNUGD_VITA_ELF_CREATE vita-elf-create HINTS "${VITASDK}/bin"
  NO_CMAKE_FIND_ROOT_PATH REQUIRED)
find_program (BENNUGD_VITA_MAKE_FSELF vita-make-fself HINTS "${VITASDK}/bin"
  NO_CMAKE_FIND_ROOT_PATH REQUIRED)
find_program (BENNUGD_VITA_MKSFOEX vita-mksfoex HINTS "${VITASDK}/bin"
  NO_CMAKE_FIND_ROOT_PATH REQUIRED)
find_program (BENNUGD_VITA_PACK_VPK vita-pack-vpk HINTS "${VITASDK}/bin"
  NO_CMAKE_FIND_ROOT_PATH REQUIRED)

set (_vita_dcb_dir "${CMAKE_CURRENT_BINARY_DIR}/vita-demos")
bennugd_compile_demos ("${_vita_dcb_dir}" _vita_dcbs)
bennugd_package_icon (vita.png _vita_icon)
set (_vita_icon_args)
if (_vita_icon)
  set (_vita_icon_args -a "${_vita_icon}=sce_sys/icon0.png")
endif ()
set (_vita_main_args)   # none for a native game (HostDemos.cmake)
if (_vita_dcbs_MAIN)
  set (_vita_main_args -a "${_vita_dcbs_MAIN}=main.dcb")
endif ()

set (_vita_assets "${CMAKE_CURRENT_LIST_DIR}/../assets")
set (_vita_app "${CMAKE_CURRENT_BINARY_DIR}/vita-app")
set (_vita_velf "${_vita_app}/bgdi.velf")
set (_vita_eboot "${_vita_app}/eboot.bin")
set (_vita_sfo "${_vita_app}/param.sfo")
set (_vita_vpk "${_vita_app}/${BENNUGD_PKG_NAME}.vpk")
set (_vita_vpk_tmp "${_vita_app}/${BENNUGD_PKG_NAME}.tmp.vpk")
add_custom_command (OUTPUT "${_vita_vpk}"
  BYPRODUCTS "${_vita_velf}" "${_vita_eboot}" "${_vita_sfo}"
  COMMAND "${CMAKE_COMMAND}" -E make_directory "${_vita_app}"
  COMMAND "${BENNUGD_VITA_ELF_CREATE}" "$<TARGET_FILE:bgdi>" "${_vita_velf}"
  COMMAND "${BENNUGD_VITA_MAKE_FSELF}" -u "${_vita_velf}" "${_vita_eboot}"
  COMMAND "${BENNUGD_VITA_MKSFOEX}" -s TITLE_ID=BGDV${BENNUGD_PKG_ID}
    -d PARENTAL_LEVEL=1 -d ATTRIBUTE2=12 "${BENNUGD_TITLE}" "${_vita_sfo}"
  COMMAND "${CMAKE_COMMAND}" -E rm -f "${_vita_vpk_tmp}"
  COMMAND "${BENNUGD_VITA_PACK_VPK}" -s "${_vita_sfo}" -b "${_vita_eboot}"
    ${_vita_main_args} ${_vita_icon_args} -a "${_vita_assets}/key2joy.cfg=key2joy.cfg"
    "${_vita_vpk_tmp}"
  COMMAND "${CMAKE_COMMAND}" -E rename "${_vita_vpk_tmp}" "${_vita_vpk}"
  DEPENDS bgdi ${_vita_dcbs_MAIN} ${_vita_icon} "${_vita_assets}/key2joy.cfg"
    "${BENNUGD_VITA_ELF_CREATE}" "${BENNUGD_VITA_MAKE_FSELF}"
    "${BENNUGD_VITA_MKSFOEX}" "${BENNUGD_VITA_PACK_VPK}"
  COMMENT "Packaging ${BENNUGD_PKG_NAME}.vpk"
  VERBATIM
)
add_custom_target (vita_package ALL DEPENDS "${_vita_vpk}" ${_vita_dcbs} ${_vita_dcbs_MAIN})

install (PROGRAMS "$<TARGET_FILE:bgdi>" DESTINATION . RENAME bgdi.elf)
install (FILES "${_vita_vpk}" "${_vita_eboot}" DESTINATION .)
if (_vita_dcbs_MAIN)   # none for a native game (HostDemos.cmake)
  install (FILES "${_vita_dcbs_MAIN}" DESTINATION . RENAME main.dcb)
endif ()
