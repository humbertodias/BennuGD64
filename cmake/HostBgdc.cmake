# bgdc for the build machine, for steps that compile BennuGD programs at build
# time: the demos of a port package (ports/shared/cmake/HostDemos.cmake) and a
# native game (BENNUGD_NATIVE_PRG, doc/native.md).
#
#   bennugd_host_bgdc (<out_var>)
#
# Sets <out_var> to the path of that bgdc. When the build runs on the machine it
# targets, that is this build's own bgdc; a cross build adds the target
# bennugd_host_bgdc, which builds bgdc with the host preset in <build>/host.
# Steps that run it depend on <out_var> and on bennugd_host_bgdc_target.

include_guard (GLOBAL)
include (ExternalProject)

function (bennugd_host_bgdc output)
  # bgdc may be defined later (core/CMakeLists.txt adds bgdi first): only its name is used here.
  if (NOT CMAKE_CROSSCOMPILING AND NOT INTERPRETER_ONLY)
    if (NOT TARGET bennugd_host_bgdc_target)
      add_custom_target (bennugd_host_bgdc_target)
      add_dependencies (bennugd_host_bgdc_target bgdc)
    endif ()
    set ("${output}" "$<TARGET_FILE:bgdc>" PARENT_SCOPE)
    return ()
  endif ()

  # Reuse zlib's source with a separate build tree.
  set (_host_build "${CMAKE_BINARY_DIR}/host")
  set (_host_bgdc "${_host_build}/core/bgdc/src/bgdc")
  if (CMAKE_HOST_WIN32)
    string (APPEND _host_bgdc ".exe")
  endif ()
  if (NOT TARGET bennugd_host_bgdc)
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
        "${CMAKE_COMMAND}" --preset host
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
    add_custom_target (bennugd_host_bgdc_target)
    add_dependencies (bennugd_host_bgdc_target bennugd_host_bgdc)
  endif ()
  set ("${output}" "${_host_bgdc}" PARENT_SCOPE)
endfunction ()
