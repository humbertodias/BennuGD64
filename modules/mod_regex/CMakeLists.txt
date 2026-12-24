bennugd_module (mod_regex SOURCES mod_regex.c regex.c LINK bgdrtm)

# Bundled GNU regex expects autoconf feature macros.
target_compile_definitions (mod_regex PRIVATE STDC_HEADERS HAVE_STRING_H)
# MSVC has no POSIX alloca in the link model used here; use malloc instead.
if (WIN32)
  target_compile_definitions (mod_regex PRIVATE REGEX_MALLOC)
endif ()
