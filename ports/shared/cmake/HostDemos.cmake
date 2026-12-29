include ("${CMAKE_SOURCE_DIR}/cmake/HostBgdc.cmake")

function (bennugd_compile_demos demo_dir output)
  # The demos are compiled on the build machine, with a bgdc that runs there.
  bennugd_host_bgdc (_host_bgdc)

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
