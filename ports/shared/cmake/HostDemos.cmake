include (ExternalProject)

function (bennugd_compile_demos host_preset demo_dir output)
  # Build the compiler for the host. Reuse zlib's source with a separate build tree.
  set (_host_build "${CMAKE_CURRENT_BINARY_DIR}/host")
  set (_host_bgdc "${_host_build}/core/bgdc/src/bgdc")
  if (CMAKE_HOST_WIN32)
    string (APPEND _host_bgdc ".exe")
  endif ()
  # Xcode exports the simulator SDK and deployment target to its build phases.
  set (_host_env "${CMAKE_COMMAND}" -E env --unset=CC --unset=CXX --unset=CFLAGS --unset=CXXFLAGS
    --unset=CMAKE_TOOLCHAIN_FILE --unset=SDKROOT --unset=MACOSX_DEPLOYMENT_TARGET
    --unset=IPHONEOS_DEPLOYMENT_TARGET --unset=TVOS_DEPLOYMENT_TARGET)
  set (_host_options)
  if (CMAKE_HOST_APPLE)
    list (APPEND _host_options -DCMAKE_OSX_SYSROOT=macosx)
  endif ()
  ExternalProject_Add (bennugd_host_bgdc
    SOURCE_DIR "${CMAKE_SOURCE_DIR}"
    BINARY_DIR "${_host_build}"
    CONFIGURE_COMMAND
      ${_host_env}
      "${CMAKE_COMMAND}" --preset "${host_preset}"
      -S "<SOURCE_DIR>" -B "<BINARY_DIR>"
      "-DBENNUGD_VERSION=${BENNUGD_PACKAGE_VERSION}"
      "-DBENNUGD_BUNDLE_DEPS=${BENNUGD_BUNDLE_DEPS}"
      "-DFETCHCONTENT_SOURCE_DIR_ZLIB=${zlib_SOURCE_DIR}"
      ${_host_options}
    BUILD_COMMAND ${_host_env} "${CMAKE_COMMAND}" --build "<BINARY_DIR>" --target bgdc
    BUILD_BYPRODUCTS "${_host_bgdc}"
    BUILD_ALWAYS TRUE
    INSTALL_COMMAND ""
  )

  file (GLOB _demo_sources CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/ports/shared/assets/demos/*.prg")
  set (_dcbs)
  foreach (_demo IN LISTS _demo_sources)
    get_filename_component (_name "${_demo}" NAME_WE)
    set (_dcb "${demo_dir}/${_name}.dcb")
    list (APPEND _dcbs "${_dcb}")
    add_custom_command (OUTPUT "${_dcb}"
      COMMAND "${CMAKE_COMMAND}" -E make_directory "${demo_dir}"
      COMMAND "${_host_bgdc}" -o "${_dcb}" "${_demo}"
      DEPENDS bennugd_host_bgdc "${_host_bgdc}" "${_demo}"
      VERBATIM
    )
  endforeach ()

  set ("${output}" "${_dcbs}" PARENT_SCOPE)
endfunction ()
