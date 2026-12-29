# Native backend (doc/native.md): each program here is built native, and its
# output must be the same as bgdi running the same DCB.

include ("${CMAKE_SOURCE_DIR}/cmake/NativeGame.cmake")

file (GLOB _native_programs CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.prg")
foreach (_prg IN LISTS _native_programs)
  get_filename_component (_name "${_prg}" NAME_WE)
  set (_game "native_${_name}")
  # <name>.txt, if there is one, goes in the DCB: the program reads it from there.
  set (_files)
  if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${_name}.txt")
    set (_files FILES "${_name}.txt")
  endif ()
  bennugd_add_native_game (${_game} "${_prg}" ${_files})
  get_target_property (_exe ${_game} BENNUGD_NATIVE_GAME)
  get_target_property (_dcb ${_game} BENNUGD_NATIVE_DCB)
  add_test (
    NAME native.${_name}
    COMMAND "${CMAKE_COMMAND}"
      -DBGDI=$<TARGET_FILE:bgdi>
      -DDCB=${_dcb}
      -DNATIVE=${_exe}
      -P "${CMAKE_CURRENT_SOURCE_DIR}/compare.cmake"
  )
  set_tests_properties (native.${_name} PROPERTIES TIMEOUT 60)
endforeach ()

# The stack effects that the native backend reads from vm_optable.h.
add_test (
  NAME native.optable_effects
  COMMAND "${CMAKE_COMMAND}" -DSOURCE=${CMAKE_SOURCE_DIR} -P "${CMAKE_CURRENT_SOURCE_DIR}/optable_effects.cmake"
)
