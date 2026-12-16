find_package (Python3 REQUIRED COMPONENTS Interpreter)
set (ZEEBO_BREW_TOOLSET "/opt/brew-toolset" CACHE PATH "BREW elf2mod toolkit")
set (_zeebo_source_script "${ZEEBO_BREW_TOOLSET}/bin/elf2mod/src/gnu/elf2mod.x")
set (_zeebo_script_patch "${CMAKE_CURRENT_LIST_DIR}/../scripts/zeebo-elf2mod-script.py")
set (ZEEBO_ELF2MOD_X "${CMAKE_CURRENT_BINARY_DIR}/elf2mod-zeebo.x")
set_property (DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_zeebo_source_script}" "${_zeebo_script_patch}")
execute_process (COMMAND "${Python3_EXECUTABLE}" "${_zeebo_script_patch}"
  "${_zeebo_source_script}" "${ZEEBO_ELF2MOD_X}" COMMAND_ERROR_IS_FATAL ANY)
