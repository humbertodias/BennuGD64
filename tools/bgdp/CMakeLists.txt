# bgdp, the BennuGD printer: the engine and version of a DCB, and its bytecode
# (-c with the source lines of bgdc -g, --dump as bgdi traces it). Plain C: it
# reads files and links nothing of the runtime.
add_executable (bgdp
  main.c
  file_io.c
  ident_dcb.c
  ident_div.c
  ident_gemix.c
  ident_divgo.c
  disasm.c
)
# The opcodes (pslang.h), and the version (bennugd_git.h).
set_property (TARGET bgdp PROPERTY INCLUDE_DIRECTORIES
  "${PROJECT_SOURCE_DIR}/core/include" "${CMAKE_BINARY_DIR}/generated")
add_dependencies (bgdp bennugd_git_header)
set_target_properties (bgdp PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
install (TARGETS bgdp RUNTIME DESTINATION .)

# tests/bgdp.py: generated files of every engine, and tests/bgdp/trace.prg
# compiled here, whose --dump must hold every line bgdi -dd traces.
enable_testing ()
if (NOT CMAKE_CROSSCOMPILING AND STATIC_MODULES AND TARGET bgdi AND NOT BENNUGD_NATIVE_PRG)
  find_package (Python3 3.9 QUIET COMPONENTS Interpreter)
  if (Python3_Interpreter_FOUND)
    add_test (NAME bgdp COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/bgdp.py"
      "$<TARGET_FILE:bgdp>" "$<TARGET_FILE:bgdc>" "$<TARGET_FILE:bgdi>")
    set_tests_properties (bgdp PROPERTIES TIMEOUT 120)
  endif ()
endif ()
