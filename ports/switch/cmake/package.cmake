include (ExternalProject)

find_program (BENNUGD_NACPTOOL nacptool REQUIRED)
find_program (BENNUGD_ELF2NRO elf2nro REQUIRED)

# Build the compiler for the host. Reuse zlib's source with a separate build tree.
set (_switch_host "${CMAKE_CURRENT_BINARY_DIR}/host")
set (_switch_bgdc "${_switch_host}/core/bgdc/src/bgdc")
if (CMAKE_HOST_WIN32)
  string (APPEND _switch_bgdc ".exe")
endif ()
ExternalProject_Add (switch_host_bgdc
  SOURCE_DIR "${CMAKE_SOURCE_DIR}"
  BINARY_DIR "${_switch_host}"
  CONFIGURE_COMMAND
    "${CMAKE_COMMAND}" -E env --unset=CC --unset=CXX --unset=CFLAGS --unset=CXXFLAGS
      --unset=CMAKE_TOOLCHAIN_FILE
    "${CMAKE_COMMAND}" --preset switch-host
    -S "<SOURCE_DIR>" -B "<BINARY_DIR>"
    "-DBENNUGD_VERSION=${BENNUGD_PACKAGE_VERSION}"
    "-DBENNUGD_BUNDLE_DEPS=${BENNUGD_BUNDLE_DEPS}"
    "-DFETCHCONTENT_SOURCE_DIR_ZLIB=${zlib_SOURCE_DIR}"
  BUILD_COMMAND "${CMAKE_COMMAND}" --build "<BINARY_DIR>" --target bgdc
  BUILD_BYPRODUCTS "${_switch_bgdc}"
  BUILD_ALWAYS TRUE
  INSTALL_COMMAND ""
)

set (_switch_dcb_dir "${CMAKE_CURRENT_BINARY_DIR}/switch-demos")
file (GLOB _switch_demo_sources CONFIGURE_DEPENDS
  "${CMAKE_SOURCE_DIR}/ports/shared/assets/demos/*.prg")
set (_switch_dcbs)
foreach (_demo IN LISTS _switch_demo_sources)
  get_filename_component (_name "${_demo}" NAME_WE)
  set (_dcb "${_switch_dcb_dir}/${_name}.dcb")
  list (APPEND _switch_dcbs "${_dcb}")
  add_custom_command (OUTPUT "${_dcb}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${_switch_dcb_dir}"
    COMMAND "${_switch_bgdc}" -o "${_dcb}" "${_demo}"
    DEPENDS switch_host_bgdc "${_switch_bgdc}" "${_demo}"
    VERBATIM
  )
endforeach ()

set (_switch_manifest "${CMAKE_CURRENT_BINARY_DIR}/switch-romfs-manifest.txt")
file (GENERATE OUTPUT "${_switch_manifest}"
  CONTENT "${BENNUGD_PACKAGE_VERSION}\n${_switch_dcbs}\n")
set (_switch_assets "${CMAKE_CURRENT_LIST_DIR}/../assets")
set (_switch_romfs "${CMAKE_CURRENT_BINARY_DIR}/romfs")
set (_switch_nacp "${CMAKE_CURRENT_BINARY_DIR}/bennugd64.nacp")
set (_switch_nro "${CMAKE_CURRENT_BINARY_DIR}/bennugd64.nro")
set (_switch_nro_tmp "${CMAKE_CURRENT_BINARY_DIR}/bennugd64.tmp.nro")
set (_switch_icon "${DEVKITPRO}/libnx/default_icon.jpg")
set (_switch_icon_args)
if (EXISTS "${_switch_icon}")
  set (_switch_icon_args "--icon=${_switch_icon}")
else ()
  set (_switch_icon "")
endif ()
add_custom_command (OUTPUT "${_switch_nro}"
  BYPRODUCTS "${_switch_nacp}"
  COMMAND "${CMAKE_COMMAND}" -E remove_directory "${_switch_romfs}"
  COMMAND "${CMAKE_COMMAND}" -E make_directory "${_switch_romfs}"
  COMMAND "${CMAKE_COMMAND}" -E copy ${_switch_dcbs} "${_switch_romfs}"
  COMMAND "${CMAKE_COMMAND}" -E copy "${_switch_dcb_dir}/hello.dcb" "${_switch_romfs}/main.dcb"
  COMMAND "${CMAKE_COMMAND}" -E copy "${_switch_assets}/key2joy.cfg" "${_switch_romfs}"
  COMMAND "${BENNUGD_NACPTOOL}" --create BennuGD64 BennuGD64 "${BENNUGD_PACKAGE_VERSION}" "${_switch_nacp}"
  COMMAND "${BENNUGD_ELF2NRO}" "$<TARGET_FILE:bgdi>" "${_switch_nro_tmp}"
    "--nacp=${_switch_nacp}" "--romfsdir=${_switch_romfs}" ${_switch_icon_args}
  COMMAND "${CMAKE_COMMAND}" -E rename "${_switch_nro_tmp}" "${_switch_nro}"
  DEPENDS bgdi ${_switch_dcbs} "${_switch_assets}/key2joy.cfg" "${_switch_manifest}"
    "${BENNUGD_NACPTOOL}" "${BENNUGD_ELF2NRO}" ${_switch_icon}
  COMMENT "Packaging bennugd64.nro"
  VERBATIM
)
add_custom_target (switch_nro ALL DEPENDS "${_switch_nro}")

install (FILES "${_switch_nro}" "${_switch_assets}/key2joy.cfg"
  "${CMAKE_CURRENT_LIST_DIR}/../scripts/repack.py" DESTINATION .)
