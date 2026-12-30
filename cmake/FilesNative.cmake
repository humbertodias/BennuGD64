# I/O backend for core/bgdcore/src/files.c: files_<platform>.c where the platform has
# one (ports/<platform>/src), else files_libretro.c in libretro builds
# (ports/libretro/src), else core/bgdcore/src/files_native.c.

function (bennugd_files_native target)
  set (_port "${CMAKE_SOURCE_DIR}/ports/${BENNUGD_TARGET_PLATFORM}/src")
  if (EXISTS "${_port}/files_${BENNUGD_PLATFORM_SUFFIX}.c")
    target_sources (${target} PRIVATE "${_port}/files_${BENNUGD_PLATFORM_SUFFIX}.c")
  elseif (BENNUGD_LIBRETRO)
    target_sources (${target} PRIVATE "${CMAKE_SOURCE_DIR}/ports/libretro/src/files_libretro.c")
  else ()
    target_sources (${target} PRIVATE "${CMAKE_SOURCE_DIR}/core/bgdcore/src/files_native.c")
  endif ()
endfunction ()
