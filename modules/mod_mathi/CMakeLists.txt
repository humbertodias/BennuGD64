bennugd_module (mod_mathi SOURCES mod_mathi.c)

if (NOT WIN32)
  target_link_libraries (mod_mathi m)
endif ()
