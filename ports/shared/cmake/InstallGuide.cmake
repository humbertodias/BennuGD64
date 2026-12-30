# INSTALL.md in the package: the package's file name, its title, and what
# bgdi is (the interpreter, a native game, or one without the interpreter).
if (BENNUGD_NATIVE_PRG AND BENNUGD_NATIVE_STANDALONE)
  set (_install_guide_build standalone)
elseif (BENNUGD_NATIVE_PRG)
  set (_install_guide_build native)
else ()
  set (_install_guide_build interpreter)
endif ()
install (CODE "
  execute_process (COMMAND bash \"${CMAKE_SOURCE_DIR}/scripts/generate-install-md.sh\"
    \"bennugd64-${BENNUGD_PACKAGE_VERSION}-${BENNUGD_PACKAGE_OS}-${BENNUGD_PACKAGE_ARCH}-static\"
    \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}\"
    \"${BENNUGD_PKG_NAME}\" \"${BENNUGD_TITLE}\" \"${_install_guide_build}\" COMMAND_ERROR_IS_FATAL ANY)
")
