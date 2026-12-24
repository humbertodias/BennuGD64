# Dependencies on Wii: included by cmake/FetchDeps.cmake, which calls the
# bennugd_deps_* macros defined here at the matching step (in its scope).

set (BENNUGD_SDL3_GIT_REPOSITORY "https://github.com/lucaspcamargo/SDL3-libogc2.git")
set (BENNUGD_SDL3_REF "${BENNUGD_SDL3_WII_REF}")

macro (bennugd_deps_sdl3_options)
  set (SDL_SYSTEM_ICONV OFF CACHE BOOL "" FORCE)
  set (SDL_OPENGL OFF CACHE BOOL "" FORCE)
  set (SDL_OPENGLES OFF CACHE BOOL "" FORCE)
  set (SDL_RENDER_GPU OFF CACHE BOOL "" FORCE)
  set (SDL_HIDAPI OFF CACHE BOOL "" FORCE)
  set (SDL_VIRTUAL_JOYSTICK OFF CACHE BOOL "" FORCE)
endmacro ()

macro (bennugd_deps_mixer_target)
  # libogc has u8, not uint8. Keep SDL_mixer's aliases (undo a prior Wii patch
  # that stripped them from a cached FetchContent tree).
  set (_stb "${sdl3_mixer_SOURCE_DIR}/src/decoder_stb_vorbis.c")
  if (EXISTS "${_stb}")
    file (READ "${_stb}" _stb_txt)
    if (_stb_txt MATCHES "libogc gctypes.h may already provide")
      string (REPLACE
        "/* libogc gctypes.h may already provide these integer aliases */\n"
        "typedef Uint8 uint8;\ntypedef Sint8 int8;\ntypedef Uint16 uint16;\ntypedef Sint16 int16;\ntypedef Uint32 uint32;\ntypedef Sint32 int32;\n"
        _stb_txt "${_stb_txt}")
      file (WRITE "${_stb}" "${_stb_txt}")
    endif ()
  endif ()
endmacro ()
