# cmake -DSRC=<file or empty> -DDST=<file> -P copy_optional.cmake
# Copies SRC to DST when SRC is set: a port package's main.dcb, which a native
# game (BENNUGD_NATIVE_PRG) does not have (HostDemos.cmake).
if (SRC)
  configure_file ("${SRC}" "${DST}" COPYONLY)
endif ()
