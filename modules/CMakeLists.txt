# Each entry pairs the source directory with its CMake target.
set (_module_entries
  libgrbase:grbase
  libvideo:video
  libblit:blit
  librender:render
  libdraw:draw
  libfont:font
  libtext:text
  libsdlhandler:sdlhandler
  libwm:wm
  libkey:key
  libmouse:mouse
  libjoy:joy
  libscroll:scroll
  libbgload:bgload
  mod_scroll:mod_scroll
  mod_mouse:mod_mouse
  mod_map:mod_map
  mod_video:mod_video
  mod_screen:mod_screen
  mod_blendop:mod_blendop
  mod_text:mod_text
  mod_draw:mod_draw
  mod_grproc:mod_grproc
  mod_effects:mod_effects
  mod_key:mod_key
  mod_cd:mod_cd
  mod_dir:mod_dir
  mod_file:mod_file
  mod_crypt:mod_crypt
  mod_joy:mod_joy
  mod_math:mod_math
  mod_mathi:mod_mathi
  mod_mem:mod_mem
  mod_proc:mod_proc
  mod_rand:mod_rand
  mod_regex:mod_regex
  mod_say:mod_say
  mod_sort:mod_sort
  mod_sound:mod_sound
  mod_string:mod_string
  mod_sys:mod_sys
  mod_time:mod_time
  mod_timers:mod_timers
  mod_path:mod_path
  mod_wm:mod_wm
  mod_debug:mod_debug
  mod_flic:mod_flic
  mod_m7:mod_m7
  mod_wpad:mod_wpad
)

set (_module_targets)
foreach (_entry IN LISTS _module_entries)
  string (REPLACE ":" ";" _module "${_entry}")
  list (GET _module 0 _module_dir)
  list (GET _module 1 _module_target)
  if (NO_SOUND AND NOT STATIC_MODULES AND _module_target STREQUAL "mod_sound")
    continue ()
  endif ()
  add_subdirectory ("${_module_dir}")
  list (APPEND _module_targets "${_module_target}")
endforeach ()
set (BENNUGD_MODULE_TARGETS "${_module_targets}" PARENT_SCOPE)
