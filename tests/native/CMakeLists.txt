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
  # The same game without the interpreter and bgdrtm (static builds).
  if (STATIC_MODULES)
    bennugd_add_native_game (standalone_${_name} "${_prg}" ${_files} STANDALONE)
    get_target_property (_exe standalone_${_name} BENNUGD_NATIVE_GAME)
    get_target_property (_dcb standalone_${_name} BENNUGD_NATIVE_DCB)
    add_test (
      NAME native.standalone.${_name}
      COMMAND "${CMAKE_COMMAND}"
        -DBGDI=$<TARGET_FILE:bgdi>
        -DDCB=${_dcb}
        -DNATIVE=${_exe}
        -P "${CMAKE_CURRENT_SOURCE_DIR}/compare.cmake"
    )
    set_tests_properties (native.standalone.${_name} PROPERTIES TIMEOUT 60)
  endif ()
endforeach ()

# bgdc --project: the C of a project builds and prints what bgdi prints, and
# the project's CMakeLists.txt configures with this checkout.
bennugd_add_native_game (native_project_time "${CMAKE_CURRENT_SOURCE_DIR}/time.prg" PROJECT)
get_target_property (_exe native_project_time BENNUGD_NATIVE_GAME)
get_target_property (_dcb native_project_time BENNUGD_NATIVE_DCB)
get_target_property (_project native_project_time BENNUGD_NATIVE_PROJECT)
add_test (
  NAME native.project
  COMMAND "${CMAKE_COMMAND}"
    -DBGDI=$<TARGET_FILE:bgdi>
    -DDCB=${_dcb}
    -DNATIVE=${_exe}
    -P "${CMAKE_CURRENT_SOURCE_DIR}/compare.cmake"
)
add_test (
  NAME native.project_files
  COMMAND "${CMAKE_COMMAND}"
    -DPROJECT=${_project}
    -DNAME=time
    -DSOURCE=${CMAKE_SOURCE_DIR}
    -P "${CMAKE_CURRENT_SOURCE_DIR}/project_files.cmake"
)
set_tests_properties (native.project native.project_files PROPERTIES TIMEOUT 60)

# bgdc --project --standalone: the project's game without the interpreter.
if (STATIC_MODULES)
  bennugd_add_native_game (standalone_project_time "${CMAKE_CURRENT_SOURCE_DIR}/time.prg" PROJECT STANDALONE)
  get_target_property (_exe standalone_project_time BENNUGD_NATIVE_GAME)
  get_target_property (_dcb standalone_project_time BENNUGD_NATIVE_DCB)
  get_target_property (_project standalone_project_time BENNUGD_NATIVE_PROJECT)
  add_test (
    NAME native.standalone.project
    COMMAND "${CMAKE_COMMAND}"
      -DBGDI=$<TARGET_FILE:bgdi>
      -DDCB=${_dcb}
      -DNATIVE=${_exe}
      -P "${CMAKE_CURRENT_SOURCE_DIR}/compare.cmake"
  )
  add_test (
    NAME native.standalone.project_files
    COMMAND "${CMAKE_COMMAND}"
      -DPROJECT=${_project}
      -DNAME=time
      -DSOURCE=${CMAKE_SOURCE_DIR}
      -DSTANDALONE=ON
      -P "${CMAKE_CURRENT_SOURCE_DIR}/project_files.cmake"
  )
  set_tests_properties (native.standalone.project native.standalone.project_files PROPERTIES TIMEOUT 60)
endif ()

# The stack effects that the native backend reads from vm_optable.h.
add_test (
  NAME native.optable_effects
  COMMAND "${CMAKE_COMMAND}" -DSOURCE=${CMAKE_SOURCE_DIR} -P "${CMAKE_CURRENT_SOURCE_DIR}/optable_effects.cmake"
)
