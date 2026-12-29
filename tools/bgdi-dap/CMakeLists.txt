include ("${PROJECT_SOURCE_DIR}/cmake/NlohmannJson.cmake")

add_executable (bgdi-dap main.cpp)
# The legacy DES include directory contains a file named version that shadows <version>.
set_property (TARGET bgdi-dap PROPERTY INCLUDE_DIRECTORIES "")
# bennugd_git.h (the version for --version) by path: generated/VERSION would also shadow <version>.
target_compile_definitions (bgdi-dap PRIVATE BENNUGD_GIT_HEADER="${BENNUGD_GIT_HEADER}")
add_dependencies (bgdi-dap bennugd_git_header)
set_target_properties (bgdi-dap PROPERTIES
  CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
find_package (Threads REQUIRED)
target_link_libraries (bgdi-dap Threads::Threads nlohmann_json::nlohmann_json ${BENNUGD_SDL3_TARGET})
if (WIN32)
  # attach connects to bgdi-debug --listen over TCP.
  target_link_libraries (bgdi-dap ws2_32)
endif ()
if (MINGW)
  target_link_options (bgdi-dap PRIVATE -static-libgcc -static-libstdc++)
endif ()
add_dependencies (bgdi-dap bgdc bgdi-debug)
install (TARGETS bgdi-dap RUNTIME DESTINATION .)
install (FILES LICENSE.nlohmann-json.txt DESTINATION .)

if (NOT CMAKE_CROSSCOMPILING)
  find_package (Python3 3.9 QUIET COMPONENTS Interpreter)
  if (Python3_Interpreter_FOUND)
    enable_testing ()
    add_test (NAME dap.integration COMMAND "${Python3_EXECUTABLE}"
      "${PROJECT_SOURCE_DIR}/tests/dap.py" "$<TARGET_FILE:bgdi-dap>" "$<TARGET_FILE:bgdc>"
      "$<TARGET_FILE:bgdi-debug>")
    set_tests_properties (dap.integration PROPERTIES TIMEOUT 60)
    # The stand-in for ssh is a shell script.
    if (NOT WIN32)
      add_test (NAME dap.ssh COMMAND "${Python3_EXECUTABLE}"
        "${PROJECT_SOURCE_DIR}/tests/dap_ssh.py" "$<TARGET_FILE:bgdi-dap>" "$<TARGET_FILE:bgdc>"
        "$<TARGET_FILE:bgdi-debug>")
      set_tests_properties (dap.ssh PROPERTIES TIMEOUT 120)
      # bgdi-debug --listen is not available on Windows.
      add_test (NAME dap.attach COMMAND "${Python3_EXECUTABLE}"
        "${PROJECT_SOURCE_DIR}/tests/dap_attach.py" "$<TARGET_FILE:bgdi-dap>" "$<TARGET_FILE:bgdc>"
        "$<TARGET_FILE:bgdi-debug>")
      set_tests_properties (dap.attach PROPERTIES TIMEOUT 120)
    endif ()
    # It runs bgdi as the interpreter; with BENNUGD_NATIVE_PRG, bgdi is that
    # game (doc/native.md), which takes no DCB and no --debug.
    if (NOT BENNUGD_NATIVE_PRG)
      add_test (NAME ide.modes COMMAND "${Python3_EXECUTABLE}"
        "${PROJECT_SOURCE_DIR}/tests/ide_modes.py" "$<TARGET_FILE:bgdc>" "$<TARGET_FILE:bgdi>"
        "$<TARGET_FILE:bgdi-debug>")
      set_tests_properties (ide.modes PROPERTIES TIMEOUT 120)
    endif ()
    add_test (NAME screen.colors COMMAND "${Python3_EXECUTABLE}"
      "${PROJECT_SOURCE_DIR}/tests/screen_colors.py" "$<TARGET_FILE:bgdc>" "$<TARGET_FILE:bgdi-debug>")
    set_tests_properties (screen.colors PROPERTIES TIMEOUT 120)
  endif ()
endif ()
