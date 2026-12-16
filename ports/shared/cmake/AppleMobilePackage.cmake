include ("${CMAKE_SOURCE_DIR}/ports/shared/cmake/HostDemos.cmake")

string (TOLOWER "${CMAKE_SYSTEM_NAME}" _apple_port)
set (_apple_dcb_dir "${CMAKE_CURRENT_BINARY_DIR}/apple-demos")
bennugd_compile_demos ("${_apple_port}-host" "${_apple_dcb_dir}" _apple_dcbs)

add_custom_target (apple_mobile_package ALL DEPENDS bgdi ${_apple_dcbs})
# Install the demo after the bundle so this also works with Xcode's SDK-specific output directory.
install (FILES "${_apple_dcb_dir}/hello.dcb" DESTINATION bgdi.app RENAME main.dcb)
