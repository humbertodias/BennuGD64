# CTest smokes: banner text and compiling ports/shared/assets/demos/hello.prg.
# Cross-compiled Windows binaries cannot run on the Linux builder.

enable_testing ()

if (NOT TARGET bgdc)
  return ()
endif ()
# BENNUGD_NATIVE_PRG: bgdi is a game, not the interpreter these tests run.
if (BENNUGD_NATIVE_PRG)
  return ()
endif ()

set (_smoke_dir "${CMAKE_SOURCE_DIR}/cmake")
set (_hello_prg "${CMAKE_SOURCE_DIR}/ports/shared/assets/demos/hello.prg")
set (_hello_dcb "${CMAKE_BINARY_DIR}/smoke-hello.dcb")

set (_can_run_native TRUE)
if (CMAKE_CROSSCOMPILING AND NOT CMAKE_SYSTEM_NAME MATCHES "WASI")
  set (_can_run_native FALSE)
endif ()

if (CMAKE_SYSTEM_NAME MATCHES "WASI")
  find_program (WASMTIME_EXECUTABLE wasmtime)
  if (WASMTIME_EXECUTABLE)
    add_test (
      NAME smoke.bgdc.help
      COMMAND "${CMAKE_COMMAND}"
        -DBINARY=$<TARGET_FILE:bgdc>
        -DPATTERN=BGDC|Compiler
        -DWASMTIME=${WASMTIME_EXECUTABLE}
        -P "${_smoke_dir}/smoke_banner.cmake"
    )
    add_test (
      NAME smoke.bgdc.hello
      COMMAND "${CMAKE_COMMAND}"
        -DBGDC=$<TARGET_FILE:bgdc>
        -DPRG=${_hello_prg}
        -DOUT=${_hello_dcb}
        -DWASMTIME=${WASMTIME_EXECUTABLE}
        -DBINARY_DIR=${CMAKE_BINARY_DIR}
        -P "${_smoke_dir}/smoke_compile.cmake"
    )
  endif ()
elseif (_can_run_native)
  add_test (
    NAME smoke.bgdc.help
    COMMAND "${CMAKE_COMMAND}"
      -DBINARY=$<TARGET_FILE:bgdc>
      -DPATTERN=BGDC|Compiler
      -P "${_smoke_dir}/smoke_banner.cmake"
  )
  if (TARGET bgdi AND NOT BENNUGD_LIBRETRO)
    add_test (
      NAME smoke.bgdi.help
      COMMAND "${CMAKE_COMMAND}"
        -DBINARY=$<TARGET_FILE:bgdi>
        -DPATTERN=BGDI|Interpreter
        -P "${_smoke_dir}/smoke_banner.cmake"
    )
  endif ()
  if (TARGET bgdi-debug)
    add_test (
      NAME smoke.bgdi-debug.help
      COMMAND "${CMAKE_COMMAND}"
        -DBINARY=$<TARGET_FILE:bgdi-debug>
        -DPATTERN=--debug
        -P "${_smoke_dir}/smoke_banner.cmake"
    )
  endif ()
  # Shared builds load plugins from <appexepath>/modules/; that layout exists
  # after cmake --install, not in the build tree.
  if (STATIC_MODULES)
    add_test (
      NAME smoke.bgdc.hello
      COMMAND "${CMAKE_COMMAND}"
        -DBGDC=$<TARGET_FILE:bgdc>
        -DPRG=${_hello_prg}
        -DOUT=${_hello_dcb}
        -P "${_smoke_dir}/smoke_compile.cmake"
    )
    find_package (Python3 3.9 QUIET COMPONENTS Interpreter)
    if (TARGET bgdi AND NOT BENNUGD_LIBRETRO AND Python3_Interpreter_FOUND)
      add_test (NAME fpg.codes COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_SOURCE_DIR}/tests/fpg_codes.py" $<TARGET_FILE:bgdc> $<TARGET_FILE:bgdi>)
      set_tests_properties (fpg.codes PROPERTIES TIMEOUT 60)
    endif ()
    # Native backend: tests/native builds each program native and compares it with bgdi.
    if (TARGET bgdi AND NOT BENNUGD_LIBRETRO)
      add_subdirectory ("${CMAKE_SOURCE_DIR}/tests/native" "${CMAKE_BINARY_DIR}/tests/native")
    endif ()
  endif ()
endif ()
