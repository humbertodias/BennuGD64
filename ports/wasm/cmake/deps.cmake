# Dependencies on WebAssembly: included by cmake/FetchDeps.cmake, which calls the
# bennugd_deps_* macros defined here at the matching step (in its scope).

macro (bennugd_deps_sdl3_options)
  # Browser Gamepad API only. SDL's virtual joystick appears as a fake pad
  # at init and makes games assign P1 to a stick that is not a real device.
  set (SDL_VIRTUAL_JOYSTICK OFF CACHE BOOL "" FORCE)
endmacro ()
