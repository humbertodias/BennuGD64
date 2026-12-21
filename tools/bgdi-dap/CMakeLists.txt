find_package (nlohmann_json 3.11 QUIET)
if (NOT TARGET nlohmann_json::nlohmann_json)
  include (FetchContent)
  FetchContent_Declare (nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz
    URL_HASH SHA256=42f6e95cad6ec532fd372391373363b62a14af6d771056dbfc86160e6dfff7aa)
  FetchContent_MakeAvailable (nlohmann_json)
endif ()

add_executable (bgdi-dap main.cpp)
# The legacy DES include directory contains a file named version that shadows <version>.
set_property (TARGET bgdi-dap PROPERTY INCLUDE_DIRECTORIES "")
set_target_properties (bgdi-dap PROPERTIES
  CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
find_package (Threads REQUIRED)
target_link_libraries (bgdi-dap PRIVATE Threads::Threads nlohmann_json::nlohmann_json ${BENNUGD_SDL3_TARGET})
if (MINGW)
  target_link_options (bgdi-dap PRIVATE -static-libgcc -static-libstdc++)
endif ()
add_dependencies (bgdi-dap bgdc bgdi)
install (TARGETS bgdi-dap RUNTIME DESTINATION .)
install (FILES LICENSE.nlohmann-json.txt DESTINATION .)

if (NOT CMAKE_CROSSCOMPILING)
  find_package (Python3 3.9 QUIET COMPONENTS Interpreter)
  if (Python3_Interpreter_FOUND)
    enable_testing ()
    add_test (NAME dap.integration COMMAND "${Python3_EXECUTABLE}"
      "${PROJECT_SOURCE_DIR}/tests/dap.py" "$<TARGET_FILE:bgdi-dap>" "$<TARGET_FILE:bgdc>")
    set_tests_properties (dap.integration PROPERTIES TIMEOUT 60)
  endif ()
endif ()
