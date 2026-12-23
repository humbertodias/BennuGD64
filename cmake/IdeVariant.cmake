# bgdi and bgdi-debug share every runtime and module library. The libraries hold the
# sources compiled without the IDE integrations (BENNUGD_IDE_DEFINITIONS), so bgdi runs
# games without their overhead. The few sources that change with them are compiled a
# second time with the integrations, and bgdi-debug links those objects directly. The
# linker then never takes the library copy of these files: archive members are only
# loaded for undefined symbols, and a mismatch fails the link with duplicate symbols.
#
#   bennugd_ide_sources (<owner target> <source>...)
#
# The sources must also be in the owner target. Call it after the owner's
# target_link_libraries so that both copies compile with the same include directories.

function (bennugd_ide_sources owner)
  if (NOT BENNUGD_IDE_DEFINITIONS)
    return ()
  endif ()
  get_target_property (_libraries "${owner}" LINK_LIBRARIES)
  if (NOT _libraries)
    set (_libraries)
  endif ()
  set (_objects "${owner}_ide")
  add_library ("${_objects}" OBJECT ${ARGN})
  # Usage requirements only (include directories, definitions): objects do not link.
  target_link_libraries ("${_objects}" PRIVATE ${_libraries})
  target_compile_definitions ("${_objects}" PRIVATE
    $<TARGET_PROPERTY:${owner},COMPILE_DEFINITIONS> ${BENNUGD_IDE_DEFINITIONS})
  target_compile_options ("${_objects}" PRIVATE $<TARGET_PROPERTY:${owner},COMPILE_OPTIONS>)
  target_include_directories ("${_objects}" PRIVATE
    $<TARGET_PROPERTY:${owner},INCLUDE_DIRECTORIES>)
  set_property (GLOBAL APPEND PROPERTY BENNUGD_IDE_OBJECTS "${_objects}")
endfunction ()

# Add every IDE object library to bgdi-debug.
function (bennugd_link_ide_objects target)
  get_property (_libraries GLOBAL PROPERTY BENNUGD_IDE_OBJECTS)
  foreach (_objects IN LISTS _libraries)
    target_sources ("${target}" PRIVATE $<TARGET_OBJECTS:${_objects}>)
  endforeach ()
endfunction ()
