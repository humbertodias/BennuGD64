include ("${CMAKE_SOURCE_DIR}/ports/shared/cmake/HostDemos.cmake")
find_package (Python3 REQUIRED COMPONENTS Interpreter)
set (PS5_NATIVE_TOOLS "/opt/ps5-native" CACHE PATH "PS5 native application tools")
set (_ps5_dcb_dir "${CMAKE_CURRENT_BINARY_DIR}/ps5-demos")
bennugd_compile_demos ("${_ps5_dcb_dir}" _ps5_dcbs)

# The native title needs different SDL settings from the standalone payload.
set (_ps5_native_build "${CMAKE_CURRENT_BINARY_DIR}/native")
# A native game (BENNUGD_NATIVE_PRG) is the title's eboot.bin too, with the
# package's values.
set (_ps5_native_args)
foreach (_ps5_var IN ITEMS BENNUGD_NATIVE_PRG BENNUGD_NATIVE_FILES BENNUGD_PACKAGE_TITLE
    BENNUGD_PACKAGE_NAME BENNUGD_PACKAGE_ID BENNUGD_PACKAGE_ICONS)
  if (NOT "${${_ps5_var}}" STREQUAL "")
    string (REPLACE ";" "$<SEMICOLON>" _ps5_value "${${_ps5_var}}")
    list (APPEND _ps5_native_args "-D${_ps5_var}=${_ps5_value}")
  endif ()
endforeach ()
set (_ps5_eboot "${_ps5_native_build}/core/bgdi/src/eboot.bin")
ExternalProject_Add (ps5_native_title
  SOURCE_DIR "${CMAKE_SOURCE_DIR}" BINARY_DIR "${_ps5_native_build}"
  CONFIGURE_COMMAND "${CMAKE_COMMAND}" --preset ps5-x86_64
    -S "<SOURCE_DIR>" -B "<BINARY_DIR>"
    -DBENNUGD_PS5_NATIVE_TITLE=ON "-DPS5_NATIVE_TOOLS=${PS5_NATIVE_TOOLS}"
    "-DBENNUGD_VERSION=${BENNUGD_PACKAGE_VERSION}"
    "-DFETCHCONTENT_SOURCE_DIR_ZLIB=${zlib_SOURCE_DIR}"
    "-DFETCHCONTENT_SOURCE_DIR_LIBPNG=${libpng_SOURCE_DIR}"
    "-DFETCHCONTENT_SOURCE_DIR_SDL3=${sdl3_SOURCE_DIR}"
    "-DFETCHCONTENT_SOURCE_DIR_SDL3_MIXER=${sdl3_mixer_SOURCE_DIR}"
    "-DFETCHCONTENT_SOURCE_DIR_LIBXMP=${libxmp_SOURCE_DIR}"
    ${_ps5_native_args}
  BUILD_COMMAND "${CMAKE_COMMAND}" --build "<BINARY_DIR>" --target bgdi_ps5_native
  BUILD_ALWAYS TRUE BUILD_BYPRODUCTS "${_ps5_eboot}"
  DEPENDS bgdi INSTALL_COMMAND ""
)
set (_ps5_assets "${CMAKE_CURRENT_LIST_DIR}/../assets")
set (_ps5_title "${CMAKE_CURRENT_BINARY_DIR}/ps5-title")
set (_ps5_archive "${CMAKE_CURRENT_BINARY_DIR}/bennugd64-ps5-title.zip")
set (_ps5_make_title "${CMAKE_CURRENT_LIST_DIR}/../scripts/make-title.py")
add_custom_command (OUTPUT "${_ps5_archive}"
  COMMAND "${CMAKE_COMMAND}" -E make_directory "${_ps5_title}/sce_sys" "${_ps5_title}/sce_module" "${_ps5_title}/data"
  COMMAND "${CMAKE_COMMAND}" -E copy "${_ps5_eboot}" "${_ps5_title}/eboot.bin"
  COMMAND chmod +x "${_ps5_title}/eboot.bin"
  COMMAND "${CMAKE_COMMAND}" -E copy "${PS5_NATIVE_TOOLS}/libc.prx" "${_ps5_title}/sce_module"
  COMMAND "${CMAKE_COMMAND}" -E copy "${PS5_NATIVE_TOOLS}/LICENSE" "${_ps5_title}/sce_module/libc.prx.LICENSE.txt"
  COMMAND "${CMAKE_COMMAND}" "-DSRC=${_ps5_dcbs_MAIN}" "-DDST=${_ps5_title}/data/main.dcb" -P "${BENNUGD_COPY_OPTIONAL}"
  COMMAND "${CMAKE_COMMAND}" -E copy "${_ps5_assets}/key2joy.cfg" "${_ps5_title}/data"
  COMMAND "${CMAKE_COMMAND}" -E copy "${_ps5_assets}/key2joy.cfg" "${_ps5_title}"
  COMMAND "${Python3_EXECUTABLE}" "${_ps5_make_title}" "${_ps5_title}" "${_ps5_archive}.tmp" "${_ps5_assets}/pkg.env"
    "${BENNUGD_PACKAGE_TITLE}"
  COMMAND "${CMAKE_COMMAND}" -E rename "${_ps5_archive}.tmp" "${_ps5_archive}"
  DEPENDS ps5_native_title "${_ps5_eboot}" ${_ps5_dcbs_MAIN}
    "${_ps5_assets}/key2joy.cfg" "${_ps5_assets}/pkg.env" "${_ps5_make_title}"
    "${PS5_NATIVE_TOOLS}/libc.prx" "${PS5_NATIVE_TOOLS}/LICENSE"
  VERBATIM
)
add_custom_target (ps5_package ALL DEPENDS "${_ps5_archive}" ${_ps5_dcbs} ${_ps5_dcbs_MAIN})
install (FILES "${_ps5_archive}" ${_ps5_dcbs} DESTINATION .)
if (_ps5_dcbs_MAIN)   # none for a native game (HostDemos.cmake)
  install (FILES "${_ps5_dcbs_MAIN}" DESTINATION . RENAME main.dcb)
endif ()
