# Dependencies on Nintendo Switch: included by cmake/FetchDeps.cmake, which calls the
# bennugd_deps_* macros defined here at the matching step (in its scope).

set (BENNUGD_SDL3_GIT_REPOSITORY "https://github.com/devkitPro/SDL.git")
set (BENNUGD_SDL3_REF "${BENNUGD_SDL3_SWITCH_REF}")

macro (bennugd_deps_sdl3_options)
  # newlib has no iconv; static try_compile must not claim GNU libc extras.
  set (SDL_SYSTEM_ICONV OFF CACHE BOOL "" FORCE)
endmacro ()
