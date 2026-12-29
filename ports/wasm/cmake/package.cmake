include (ExternalProject)
set (BENNUGD_WASI_SDK_VERSION "${BENNUGD_PIN_WASI_SDK_VERSION}" CACHE STRING "WASI SDK version")
set (BENNUGD_WASI_SDK_VERSION_FULL "${BENNUGD_PIN_WASI_SDK_VERSION_FULL}" CACHE STRING "WASI SDK release")
set (_wasi_binary "${CMAKE_CURRENT_BINARY_DIR}/wasi")
set (_wasi_bgdc "${_wasi_binary}/core/bgdc/src/bgdc.wasm")
ExternalProject_Add (wasm_wasi_compiler
  SOURCE_DIR "${CMAKE_SOURCE_DIR}" BINARY_DIR "${_wasi_binary}"
  CONFIGURE_COMMAND "${CMAKE_COMMAND}" -E env --unset=CC --unset=CXX --unset=CFLAGS --unset=CXXFLAGS
    --unset=CMAKE_TOOLCHAIN_FILE
    "${CMAKE_COMMAND}" --preset wasi -S "<SOURCE_DIR>" -B "<BINARY_DIR>"
    "-DBENNUGD_VERSION=${BENNUGD_PACKAGE_VERSION}"
    "-DBENNUGD_WASI_SDK_VERSION=${BENNUGD_WASI_SDK_VERSION}"
    "-DBENNUGD_WASI_SDK_VERSION_FULL=${BENNUGD_WASI_SDK_VERSION_FULL}"
    "-DFETCHCONTENT_SOURCE_DIR_ZLIB=${zlib_SOURCE_DIR}"
  BUILD_COMMAND "${CMAKE_COMMAND}" --build "<BINARY_DIR>" --target bgdc
  BUILD_BYPRODUCTS "${_wasi_bgdc}"
  BUILD_ALWAYS TRUE
  INSTALL_COMMAND ""
)
include ("${CMAKE_SOURCE_DIR}/cmake/FunctionDocs.cmake")
add_custom_target (wasm_package ALL DEPENDS bgdi wasm_wasi_compiler function_docs)
install (FILES "$<TARGET_FILE:bgdi>" DESTINATION . RENAME index.html)
install (FILES "$<TARGET_FILE_DIR:bgdi>/bgdi.js" "$<TARGET_FILE_DIR:bgdi>/bgdi.wasm"
  "${_wasi_bgdc}" DESTINATION .)
# The preloaded demos (platform.cmake): none for a native game (HostDemos.cmake),
# and then emcc writes no .data.
install (FILES "$<TARGET_FILE_DIR:bgdi>/bgdi.data" DESTINATION . OPTIONAL)
install (FILES "$<TARGET_FILE_DIR:bgdi>/bgdi.js.map" "$<TARGET_FILE_DIR:bgdi>/bgdi.wasm.map" DESTINATION . OPTIONAL)
install (DIRECTORY "${CMAKE_SOURCE_DIR}/ports/wasm/ide/" DESTINATION ide)
# Parameter names and descriptions of module functions, for the IDE's hints.
install (FILES "${BENNUGD_FUNCTION_DOCS_DIR}/functions.json" DESTINATION ide)
install (DIRECTORY "${CMAKE_SOURCE_DIR}/ports/shared/assets/demos/" DESTINATION samples FILES_MATCHING PATTERN "*.prg")
if (TARGET bgdi-debug)
  # Hosts that drive --debug (doc/ide.md) load bgdi-debug.js instead of bgdi.js.
  add_dependencies (wasm_package bgdi-debug)
  install (FILES "$<TARGET_FILE_DIR:bgdi-debug>/bgdi-debug.js" "$<TARGET_FILE_DIR:bgdi-debug>/bgdi-debug.wasm"
    DESTINATION .)
  install (FILES "$<TARGET_FILE_DIR:bgdi-debug>/bgdi-debug.data" DESTINATION . OPTIONAL)
endif ()
