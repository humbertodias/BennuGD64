install (CODE "
  execute_process (COMMAND bash \"${CMAKE_SOURCE_DIR}/scripts/generate-install-md.sh\"
    \"bennugd64-${BENNUGD_PACKAGE_VERSION}-${BENNUGD_PACKAGE_OS}-${BENNUGD_PACKAGE_ARCH}-static\"
    \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}\" COMMAND_ERROR_IS_FATAL ANY)
")
