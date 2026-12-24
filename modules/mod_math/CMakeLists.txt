bennugd_module (mod_math SOURCES mod_math.c)

if (NOT WIN32)
  target_link_libraries (mod_math m)
endif ()
