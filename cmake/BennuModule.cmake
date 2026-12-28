# Runtime and module libraries under modules/, in the order static builds link them.
# Each directory builds one target named after it without "lib" (libvideo builds video).
set (BENNUGD_MODULE_DIRS
  libgrbase libbgload libblit libdraw libvideo librender libfont libtext libsdlhandler
  libwm libkey libmouse libjoy libscroll
  mod_scroll mod_mouse mod_map mod_video mod_screen mod_blendop mod_text mod_draw
  mod_grproc mod_effects mod_key mod_cd mod_dir mod_file mod_crypt mod_joy mod_math
  mod_mathi mod_mem mod_proc mod_rand mod_regex mod_say mod_sort mod_sound mod_string
  mod_sys mod_time mod_timers mod_path mod_wm mod_debug mod_flic mod_m7 mod_wpad
)

# Public headers of the runtime, used by bgdrtm, bgdi and every module, and the
# platform's own (ports/<platform>/src), which shared code includes under #ifdef.
bennugd_port_source_dirs (_bennugd_port_dirs)
add_library (bennugd_headers INTERFACE)
target_include_directories (bennugd_headers INTERFACE
  "${CMAKE_SOURCE_DIR}/core/include"
  "${CMAKE_SOURCE_DIR}/core/bgdrtm/include"
)
foreach (_bennugd_port_dir IN LISTS _bennugd_port_dirs)
  if (IS_DIRECTORY "${_bennugd_port_dir}")
    target_include_directories (bennugd_headers INTERFACE "${_bennugd_port_dir}")
  endif ()
endforeach ()

# bennugd_module (<target>
#   SOURCES <file>...            compiled on every platform
#   PLATFORM_SOURCES <stem>...   adds ports/<platform>/src/<stem>_<platform>.c where it exists
#   LINK <library>...
#   IDE_SOURCES <file>...)       compiled again for bgdi-debug (bennugd_ide_sources)
#
# A library (lib*) exports its directory to the targets that link it. A mod_* keeps its
# headers to itself: mod_regex bundles a regex.h that would hide the system one.
# Link a library after this call only if the module has no IDE_SOURCES: their copy takes
# the module's libraries as they are when it is made.
function (bennugd_module target)
  cmake_parse_arguments (PARSE_ARGV 1 _arg "" "" "SOURCES;PLATFORM_SOURCES;LINK;IDE_SOURCES")
  add_library ("${target}" ${MODULES} ${_arg_SOURCES})
  if (NOT target MATCHES "^mod_")
    target_include_directories ("${target}" PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
  endif ()
  bennugd_platform_sources ("${target}" ${_arg_PLATFORM_SOURCES})
  target_link_libraries ("${target}" bennugd_headers ${_arg_LINK})
  if (_arg_IDE_SOURCES)
    bennugd_ide_sources ("${target}" ${_arg_IDE_SOURCES})
  endif ()
endfunction ()
