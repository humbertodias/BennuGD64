include ("${CMAKE_SOURCE_DIR}/cmake/HostBgdc.cmake")

function (bennugd_compile_demos demo_dir output)
  # The demos are compiled on the build machine, with a bgdc that runs there.
  bennugd_host_bgdc (_host_bgdc)

  # A native game (BENNUGD_NATIVE_PRG, doc/native.md): the package carries no
  # demos, and the hello.dcb that a port packages as main.dcb is the game's own
  # DCB. The game runs the copy inside its executable; the port's startup still
  # finds a main.dcb, as it does with the interpreter.
  if (BENNUGD_NATIVE_PRG)
    get_filename_component (_prg "${BENNUGD_NATIVE_PRG}" ABSOLUTE)
    get_filename_component (_prg_dir "${_prg}" DIRECTORY)
    set (_files_args)
    set (_files_deps)
    foreach (_file IN LISTS BENNUGD_NATIVE_FILES)
      list (APPEND _files_args "${_file}")
      list (APPEND _files_deps "${_prg_dir}/${_file}")
    endforeach ()
    if (_files_args)
      list (PREPEND _files_args -f)   # -f takes every argument after it: keep it last
    endif ()
    add_custom_command (OUTPUT "${demo_dir}/hello.dcb"
      COMMAND "${CMAKE_COMMAND}" -E make_directory "${demo_dir}"
      COMMAND "${_host_bgdc}" -o "${demo_dir}/hello.dcb" "${_prg}" ${_files_args}
      WORKING_DIRECTORY "${_prg_dir}"
      DEPENDS bennugd_host_bgdc_target "${_host_bgdc}" "${_prg}" ${_files_deps}
      VERBATIM
    )
    # Each port's package target lists hello.dcb among its DEPENDS: the build
    # presets build that target, not all.
    set ("${output}" "" PARENT_SCOPE)
    return ()
  endif ()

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
