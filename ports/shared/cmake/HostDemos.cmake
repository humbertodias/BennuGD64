include ("${CMAKE_SOURCE_DIR}/cmake/HostBgdc.cmake")

function (bennugd_compile_demos demo_dir output)
  # The demos are compiled on the build machine, with a bgdc that runs there.
  bennugd_host_bgdc (_host_bgdc)

  # <output>_MAIN is the DCB a port packages as main.dcb: hello.dcb, or nothing
  # for a native game (BENNUGD_NATIVE_PRG, doc/native.md), whose program is in
  # its executable; it has no demos either. BENNUGD_COPY_OPTIONAL copies a
  # main.dcb that may be empty: cmake -DSRC=<_MAIN> -DDST=<path> -P it.
  set (BENNUGD_COPY_OPTIONAL "${CMAKE_SOURCE_DIR}/ports/shared/cmake/copy_optional.cmake" PARENT_SCOPE)
  if (BENNUGD_NATIVE_PRG)
    set ("${output}" "" PARENT_SCOPE)
    set ("${output}_MAIN" "" PARENT_SCOPE)
    return ()
  endif ()
  set ("${output}_MAIN" "${demo_dir}/hello.dcb" PARENT_SCOPE)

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
      DEPENDS bennugd_host_bgdc_target "${_host_bgdc}" "${_demo}"
      VERBATIM
    )
  endforeach ()

  set ("${output}" "${_dcbs}" PARENT_SCOPE)
endfunction ()
