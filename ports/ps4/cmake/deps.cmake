# Dependencies on PS4: included by cmake/FetchDeps.cmake, which calls the
# bennugd_deps_* macros defined here at the matching step (in its scope).

include ("${CMAKE_SOURCE_DIR}/ports/ps4/cmake/sdl-patches.cmake")
macro (bennugd_deps_patch_sdl3)
  bennugd_prepare_ps4_sdl ("${sdl3_SOURCE_DIR}")
endmacro ()

macro (bennugd_deps_sdl3_target)
  bennugd_ps4_strip_pthread (SDL3-static SDL3_test SDL3-shared)
endmacro ()

macro (bennugd_deps_patch_mixer)
  # try_compile is STATIC_LIBRARY, so the version-script link probe fails.
  # prospero-lld / OpenOrbis ld.lld support --version-script.
  set (LINKER_SUPPORTS_VERSION_SCRIPT TRUE)
endmacro ()

macro (bennugd_deps_mixer_target)
  bennugd_ps4_strip_pthread (SDL3_mixer-static SDL3_mixer-shared)
endmacro ()
