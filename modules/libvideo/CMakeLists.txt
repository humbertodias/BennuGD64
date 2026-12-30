bennugd_module (video
  SOURCES g_video.c g_regions.c
  PLATFORM_SOURCES g_video
  LINK bgdcore grbase ${BENNUGD_SDL3_TARGET} ZLIB::ZLIB
  IDE_SOURCES g_video.c)

add_dependencies (video bennugd_git_header)

if (BENNUGD_PLATFORM_PS5 AND BENNUGD_PS5_NATIVE_TITLE)
  target_compile_definitions (video PRIVATE BENNUGD_PS5_NATIVE_TITLE=1)
endif ()
