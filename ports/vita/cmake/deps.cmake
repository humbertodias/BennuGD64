# Dependencies on PS Vita: included by cmake/FetchDeps.cmake, which calls the
# bennugd_deps_* macros defined here at the matching step (in its scope).

macro (bennugd_deps_sdl3_options)
  set (SDL_SYSTEM_ICONV OFF CACHE BOOL "" FORCE)
  set (SDL_OPENGL OFF CACHE BOOL "" FORCE)
  set (SDL_OPENGLES OFF CACHE BOOL "" FORCE)
  set (SDL_RENDER_GPU OFF CACHE BOOL "" FORCE)
  set (SDL_HIDAPI OFF CACHE BOOL "" FORCE)
  set (SDL_VIRTUAL_JOYSTICK OFF CACHE BOOL "" FORCE)
  # try_compile is STATIC_LIBRARY; _GNU_SOURCE makes newlib declare sigaction
  # in sys/signal.h, but vitasdk libc has no sigaction (SDL_quit.c then fails
  # at link). Keep HAVE_SIGNAL_H so SDL falls back to signal().
  set (HAVE_SIGACTION OFF CACHE BOOL "" FORCE)
  set (HAVE_SIGTIMEDWAIT OFF CACHE BOOL "" FORCE)
  set (HAVE_SA_SIGACTION OFF CACHE BOOL "" FORCE)
  set (HAVE_FDATASYNC OFF CACHE BOOL "" FORCE)
  set (HAVE_GETHOSTNAME OFF CACHE BOOL "" FORCE)
endmacro ()
