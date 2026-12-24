# I/O backend for core/common/files.c: files_<platform>.c where the platform has one,
# else files_libretro.c in libretro builds, else files_native.c.

function (bennugd_files_native target)
  set (_dir "${CMAKE_SOURCE_DIR}/core/common")
  if (EXISTS "${_dir}/files_${BENNUGD_PLATFORM_SUFFIX}.c")
    target_sources (${target} PRIVATE "${_dir}/files_${BENNUGD_PLATFORM_SUFFIX}.c")
  elseif (BENNUGD_LIBRETRO)
    target_sources (${target} PRIVATE "${_dir}/files_libretro.c")
  else ()
    target_sources (${target} PRIVATE "${_dir}/files_native.c")
  endif ()
endfunction ()
