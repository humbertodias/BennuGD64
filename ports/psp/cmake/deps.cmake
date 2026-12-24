# Dependencies on PSP: included by cmake/FetchDeps.cmake, which calls the
# bennugd_deps_* macros defined here at the matching step (in its scope).

# Keep pspdev's SDL3 and build the mixer below with the same codecs as the other ports.
set (BENNUGD_SDL3_FROM_SDK TRUE)
