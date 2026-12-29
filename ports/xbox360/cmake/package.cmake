include ("${CMAKE_SOURCE_DIR}/ports/shared/cmake/HostDemos.cmake")

set (_xbox360_dcb_dir "${CMAKE_CURRENT_BINARY_DIR}/xbox360-demos")
bennugd_compile_demos ("${_xbox360_dcb_dir}" _xbox360_dcbs)
add_custom_target (xbox360_package ALL DEPENDS bgdi ${_xbox360_dcbs} "${_xbox360_dcb_dir}/hello.dcb")
install (PROGRAMS "$<TARGET_FILE_DIR:bgdi>/bgdi.elf32" DESTINATION . RENAME xenon.elf)
install (FILES "${CMAKE_CURRENT_LIST_DIR}/../assets/key2joy.cfg" ${_xbox360_dcbs} DESTINATION .)
install (FILES "${_xbox360_dcb_dir}/hello.dcb" DESTINATION . RENAME main.dcb)
