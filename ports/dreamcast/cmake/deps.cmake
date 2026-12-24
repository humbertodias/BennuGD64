# Dependencies on Dreamcast: included by cmake/FetchDeps.cmake, which calls the
# bennugd_deps_* macros defined here at the matching step (in its scope).

set (BENNUGD_SDL3_GIT_REPOSITORY "https://github.com/GPF/SDL.git")
set (BENNUGD_SDL3_REF "${BENNUGD_SDL3_DREAMCAST_REF}")

macro (bennugd_deps_sdl3_options)
  set (SDL_SYSTEM_ICONV OFF CACHE BOOL "" FORCE)
  set (SDL_OPENGL OFF CACHE BOOL "" FORCE)
  set (SDL_OPENGLES OFF CACHE BOOL "" FORCE)
  set (SDL_RENDER_GPU OFF CACHE BOOL "" FORCE)
  set (SDL_HIDAPI OFF CACHE BOOL "" FORCE)
  set (SDL_VIRTUAL_JOYSTICK OFF CACHE BOOL "" FORCE)
endmacro ()

macro (bennugd_deps_sdl3_target)
  # GPF SDL tracks keys via key_states[]. KallistiOS before the key_state_t
  # union only has matrix[]. Current KOS has both fields; leave SDL alone then.
  set (_kbd "${sdl3_SOURCE_DIR}/src/video/dreamcast/SDL_dreamcastkeyboard.c")
  set (_kos_kbd "$ENV{KOS_BASE}/kernel/arch/dreamcast/include/dc/maple/keyboard.h")
  set (_kos_key_states FALSE)
  if (EXISTS "${_kos_kbd}")
    file (READ "${_kos_kbd}" _kos_kbd_txt)
    if (_kos_kbd_txt MATCHES "bool is_down")
      set (_kos_key_states TRUE)
    endif ()
  endif ()
  if (NOT _kos_key_states AND EXISTS "${_kbd}")
    file (READ "${_kbd}" _kbd_txt)
    if (_kbd_txt MATCHES "key_states\\[i\\]\\.was_down")
      string (REPLACE
        "bool was_down = state->key_states[i].was_down;\n        bool is_down = state->key_states[i].is_down;"
        "bool is_down = (state->matrix[i] == KEY_STATE_PRESSED);"
        _kbd_txt "${_kbd_txt}")
      file (WRITE "${_kbd}" "${_kbd_txt}")
    endif ()
  endif ()
  # CreateWindowFramebuffer only allocates sdl_dc_buf[] when DOUBLE_BUFFER is
  # set; UpdateWindowFramebuffer still defaults that hint to true and sq_cpy
  # from a NULL backbuffer (first frame visible, then VRAM wiped).
  set (_fb "${sdl3_SOURCE_DIR}/src/video/dreamcast/SDL_dreamcastframebuffer.c")
  if (EXISTS "${_fb}")
    file (READ "${_fb}" _fb_txt)
    if (_fb_txt MATCHES "if \\(double_buffer\\) \\{\n            sq_cpy\\(vram_l, sdl_dc_buf")
      string (REPLACE
        "if (double_buffer) {\n            sq_cpy(vram_l, sdl_dc_buf[sdl_dc_buf_index], h * pitch);"
        "if (double_buffer && sdl_dc_buf[sdl_dc_buf_index]) {\n            sq_cpy(vram_l, sdl_dc_buf[sdl_dc_buf_index], h * pitch);"
        _fb_txt "${_fb_txt}")
      file (WRITE "${_fb}" "${_fb_txt}")
    endif ()
  endif ()
endmacro ()

macro (bennugd_deps_patch_mixer)
  # Older KallistiOS typedefs int8/uint8 in arch/types.h. That header is
  # gone on current KOS; stripping the aliases then leaves them undefined.
  set (_kos_types "$ENV{KOS_BASE}/kernel/arch/dreamcast/include/arch/types.h")
  set (_kos_has_int8 FALSE)
  if (EXISTS "${_kos_types}")
    file (READ "${_kos_types}" _kos_types_txt)
    if (_kos_types_txt MATCHES "typedef[^\n]*[ \t]int8;")
      set (_kos_has_int8 TRUE)
    endif ()
  endif ()
  set (_stb "${sdl3_mixer_SOURCE_DIR}/src/decoder_stb_vorbis.c")
  if (_kos_has_int8 AND EXISTS "${_stb}")
    file (READ "${_stb}" _stb_txt)
    string (REPLACE
      "typedef Uint8 uint8;\ntypedef Sint8 int8;\ntypedef Uint16 uint16;\ntypedef Sint16 int16;\ntypedef Uint32 uint32;\ntypedef Sint32 int32;\n"
      "/* KallistiOS already typedefs int8/uint8/... in arch/types.h */\n"
      _stb_txt "${_stb_txt}")
    file (WRITE "${_stb}" "${_stb_txt}")
  elseif (NOT _kos_has_int8)
    # libxmp can use its built-in aliases with current KallistiOS.
    set (_xmp_common "${libxmp_SOURCE_DIR}/src/common.h")
    file (READ "${_xmp_common}" _xmp_original)
    string (REPLACE
      "#elif defined _arch_dreamcast /* KallistiOS */\n#  include <arch/types.h>\n" ""
      _xmp_patched "${_xmp_original}")
    if (NOT _xmp_patched STREQUAL _xmp_original)
      file (WRITE "${_xmp_common}" "${_xmp_patched}")
    endif ()
  endif ()
endmacro ()
