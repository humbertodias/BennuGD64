include ("${CMAKE_SOURCE_DIR}/ports/shared/cmake/HostDemos.cmake")

set (_ps4_tool_hints "${OO_PS4_TOOLCHAIN}/bin/linux" "${OO_PS4_TOOLCHAIN}/bin")
find_program (BENNUGD_PS4_CREATE_FSELF create-fself HINTS ${_ps4_tool_hints} REQUIRED)
find_program (BENNUGD_PS4_PKGTOOL PkgTool.Core HINTS ${_ps4_tool_hints} REQUIRED)
find_program (BENNUGD_PS4_CREATE_GP4 create-gp4 HINTS ${_ps4_tool_hints} REQUIRED)
find_package (Python3 REQUIRED COMPONENTS Interpreter)

set (_ps4_dcb_dir "${CMAKE_CURRENT_BINARY_DIR}/ps4-demos")
bennugd_compile_demos ("${_ps4_dcb_dir}" _ps4_dcbs)

set (_ps4_assets "${CMAKE_CURRENT_LIST_DIR}/../assets")
bennugd_package_icon (ps4.png _ps4_icon)
set (_ps4_icon_script "${CMAKE_CURRENT_LIST_DIR}/../scripts/make-icon.py")
set (_ps4_package_script "${CMAKE_CURRENT_LIST_DIR}/make-package.cmake")
set (_ps4_app "${CMAKE_CURRENT_BINARY_DIR}/ps4-app")
set (_ps4_pkg_root "${_ps4_app}/pkg")
set (_ps4_pkg "${_ps4_app}/${BENNUGD_PKG_NAME}.pkg")
set (_ps4_sdk_files)
foreach (_sample IN ITEMS hello_world input)
  file (GLOB_RECURSE _sample_files CONFIGURE_DEPENDS LIST_DIRECTORIES false
    "${OO_PS4_TOOLCHAIN}/samples/${_sample}/sce_module/*"
    "${OO_PS4_TOOLCHAIN}/samples/${_sample}/sce_sys/about/right.sprx")
  list (APPEND _ps4_sdk_files ${_sample_files})
endforeach ()
set (_ps4_manifest "${CMAKE_CURRENT_BINARY_DIR}/ps4-package-manifest.txt")
file (GENERATE OUTPUT "${_ps4_manifest}" CONTENT "${_ps4_dcbs}\n${_ps4_sdk_files}\n")

add_custom_command (OUTPUT "${_ps4_pkg}"
  BYPRODUCTS "${_ps4_pkg_root}/eboot.bin"
  COMMAND "${CMAKE_COMMAND}"
    "-DPS4_ELF=$<TARGET_FILE:bgdi>"
    "-DPS4_CREATE_FSELF=${BENNUGD_PS4_CREATE_FSELF}"
    "-DPS4_PKGTOOL=${BENNUGD_PS4_PKGTOOL}"
    "-DPS4_CREATE_GP4=${BENNUGD_PS4_CREATE_GP4}"
    "-DPS4_PYTHON=${Python3_EXECUTABLE}"
    "-DPS4_ICON_SCRIPT=${_ps4_icon_script}"
    "-DPS4_SDK=${OO_PS4_TOOLCHAIN}"
    "-DPS4_ASSETS=${_ps4_assets}"
    "-DPS4_DEMOS=${_ps4_dcbs}"
    "-DPS4_HELLO=${_ps4_dcbs_MAIN}"
    "-DPS4_TITLE=${BENNUGD_PACKAGE_TITLE}" "-DPS4_ID=${BENNUGD_PACKAGE_ID}" "-DPS4_ICON=${_ps4_icon}"
    "-DPS4_PKG_ROOT=${_ps4_pkg_root}"
    "-DPS4_OUTPUT=${_ps4_pkg}"
    -P "${_ps4_package_script}"
  DEPENDS bgdi ${_ps4_dcbs} ${_ps4_dcbs_MAIN} ${_ps4_sdk_files} "${_ps4_manifest}"
    "${_ps4_assets}/pkg.env" "${_ps4_assets}/key2joy.cfg"
    "${_ps4_package_script}" "${_ps4_icon_script}" ${_ps4_icon}
    "${BENNUGD_PS4_CREATE_FSELF}" "${BENNUGD_PS4_PKGTOOL}" "${BENNUGD_PS4_CREATE_GP4}"
  COMMENT "Packaging ${BENNUGD_PKG_NAME}.pkg for PS4"
  VERBATIM
)
add_custom_target (ps4_package ALL DEPENDS "${_ps4_pkg}")

install (FILES "${_ps4_pkg}" "${_ps4_pkg_root}/eboot.bin" "${_ps4_assets}/key2joy.cfg" DESTINATION .)
if (_ps4_dcbs_MAIN)   # none for a native game (HostDemos.cmake)
  install (FILES "${_ps4_dcbs_MAIN}" DESTINATION . RENAME main.dcb)
endif ()
