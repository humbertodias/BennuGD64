include ("${CMAKE_SOURCE_DIR}/ports/shared/cmake/HostDemos.cmake")
bennugd_compile_demos (wasm-host "${CMAKE_CURRENT_BINARY_DIR}/web-demos" BENNUGD_WASM_DEMOS)
add_custom_target (wasm_demo_bytecode DEPENDS ${BENNUGD_WASM_DEMOS})
