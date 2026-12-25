include ("${PROJECT_SOURCE_DIR}/cmake/NlohmannJson.cmake")
include ("${PROJECT_SOURCE_DIR}/cmake/FunctionDocs.cmake")

add_executable (bgdc-lsp main.cpp)
# The legacy DES include directory contains a file named version that shadows <version>.
set_property (TARGET bgdc-lsp PROPERTY INCLUDE_DIRECTORIES "")
# function_docs.h: the documentation of module functions (cmake/FunctionDocs.cmake).
target_include_directories (bgdc-lsp PRIVATE "${BENNUGD_FUNCTION_DOCS_DIR}")
# bennugd_git.h by path: generated/VERSION would also shadow <version>.
target_compile_definitions (bgdc-lsp PRIVATE BENNUGD_GIT_HEADER="${BENNUGD_GIT_HEADER}")
add_dependencies (bgdc-lsp function_docs bennugd_git_header)
set_target_properties (bgdc-lsp PROPERTIES
  CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
find_package (Threads REQUIRED)
# SDL runs bgdc (SDL_Process) and finds it next to bgdc-lsp (SDL_GetBasePath).
target_link_libraries (bgdc-lsp Threads::Threads nlohmann_json::nlohmann_json ${BENNUGD_SDL3_TARGET})
if (MINGW)
  target_link_options (bgdc-lsp PRIVATE -static-libgcc -static-libstdc++)
endif ()
add_dependencies (bgdc-lsp bgdc)
install (TARGETS bgdc-lsp RUNTIME DESTINATION .)
install (FILES "${PROJECT_SOURCE_DIR}/tools/bgdi-dap/LICENSE.nlohmann-json.txt" DESTINATION .)

# Shared builds load modules from <appexepath>/modules/, which exists after cmake --install,
# not in the build tree (see cmake/SmokeTests.cmake). Run tests/lsp.py on the installed tools there.
# enable_testing here always, so that switching to shared rewrites this folder's test list.
enable_testing ()
if (NOT CMAKE_CROSSCOMPILING AND STATIC_MODULES)
  find_package (Python3 3.9 QUIET COMPONENTS Interpreter)
  if (Python3_Interpreter_FOUND)
    add_test (NAME lsp.integration COMMAND "${Python3_EXECUTABLE}"
      "${PROJECT_SOURCE_DIR}/tests/lsp.py" "$<TARGET_FILE:bgdc-lsp>" "$<TARGET_FILE:bgdc>"
      "${BENNUGD_FUNCTION_DOCS_DIR}/functions.json")
    set_tests_properties (lsp.integration PROPERTIES TIMEOUT 60)
  endif ()
endif ()
