# Dependencies on iOS: included by cmake/FetchDeps.cmake, which calls the
# bennugd_deps_* macros defined here at the matching step (in its scope).

macro (bennugd_deps_sdl3_options)
  set (SDL_OPENGL OFF CACHE BOOL "" FORCE)
  set (SDL_OPENGLES OFF CACHE BOOL "" FORCE)
  set (SDL_HIDAPI OFF CACHE BOOL "" FORCE)
  set (SDL_VIRTUAL_JOYSTICK OFF CACHE BOOL "" FORCE)
endmacro ()
