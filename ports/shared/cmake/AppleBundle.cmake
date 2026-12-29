# Makes an iOS or tvOS app bundle of an executable, from a port's assets directory
# (Info.plist, Info.plist.in, Assets.xcassets, contents/, key2joy.cfg):
#
#   bennugd_apple_bundle (<target>
#     ASSETS <dir>
#     PLATFORM <device platform>          CFBundleSupportedPlatforms, e.g. iPhoneOS
#     SIMULATOR_PLATFORM <platform>       the same in a simulator build, e.g. iPhoneSimulator
#     DEVICE_FAMILY <families>            TARGETED_DEVICE_FAMILY, e.g. "1,2"
#     [XCODE_ATTRIBUTES <name> <value>...])

function (bennugd_apple_bundle target)
  cmake_parse_arguments (PARSE_ARGV 1 _arg ""
    "ASSETS;PLATFORM;SIMULATOR_PLATFORM;DEVICE_FAMILY" "XCODE_ATTRIBUTES")

  if (NOT BENNUGD_PACKAGE_VERSION)
    set (BENNUGD_PACKAGE_VERSION "dev")
  endif ()
  # A game's title and ID (scripts/native.cmake) name the app and its bundle
  # identifier, as on Android, unless BENNUGD_BUNDLE_NAME or
  # BENNUGD_BUNDLE_IDENTIFIER were given.
  if (NOT BENNUGD_PACKAGE_TITLE STREQUAL "" AND BENNUGD_BUNDLE_NAME STREQUAL "BennuGD64")
    set (BENNUGD_BUNDLE_NAME "${BENNUGD_PACKAGE_TITLE}")
  endif ()
  if (NOT BENNUGD_PACKAGE_ID STREQUAL "" AND BENNUGD_BUNDLE_IDENTIFIER STREQUAL "org.bennugd64.player")
    set (BENNUGD_BUNDLE_IDENTIFIER "org.bennugd.game${BENNUGD_PACKAGE_ID}")
  endif ()
  set (_display_name "${BENNUGD_BUNDLE_NAME}")
  if (CMAKE_OSX_SYSROOT MATCHES "[Ss]imulator")
    set (BENNUGD_BUNDLE_SUPPORTED_PLATFORM "${_arg_SIMULATOR_PLATFORM}")
  else ()
    set (BENNUGD_BUNDLE_SUPPORTED_PLATFORM "${_arg_PLATFORM}")
  endif ()
  if (CMAKE_GENERATOR STREQUAL "Xcode")
    set (_plist "${_arg_ASSETS}/Info.plist")
  else ()
    # The plist is XML: the name goes in escaped.
    string (REPLACE "&" "&amp;" BENNUGD_BUNDLE_NAME "${BENNUGD_BUNDLE_NAME}")
    string (REPLACE "<" "&lt;" BENNUGD_BUNDLE_NAME "${BENNUGD_BUNDLE_NAME}")
    string (REPLACE ">" "&gt;" BENNUGD_BUNDLE_NAME "${BENNUGD_BUNDLE_NAME}")
    configure_file ("${_arg_ASSETS}/Info.plist.in" "${CMAKE_CURRENT_BINARY_DIR}/Info.plist" @ONLY)
    set (_plist "${CMAKE_CURRENT_BINARY_DIR}/Info.plist")
  endif ()
  set_target_properties ("${target}" PROPERTIES
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_GUI_IDENTIFIER "${BENNUGD_BUNDLE_IDENTIFIER}"
    MACOSX_BUNDLE_BUNDLE_VERSION "${BENNUGD_PACKAGE_VERSION}"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${BENNUGD_PACKAGE_VERSION}"
    MACOSX_BUNDLE_INFO_PLIST "${_plist}"
    XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "${BENNUGD_BUNDLE_IDENTIFIER}"
    XCODE_ATTRIBUTE_BENNUGD_BUNDLE_DISPLAY_NAME "${_display_name}"
    XCODE_ATTRIBUTE_MARKETING_VERSION "${BENNUGD_PACKAGE_VERSION}"
    XCODE_ATTRIBUTE_CURRENT_PROJECT_VERSION "1"
    XCODE_ATTRIBUTE_SKIP_INSTALL "NO"
    XCODE_ATTRIBUTE_INSTALL_PATH "$(LOCAL_APPS_DIR)"
    XCODE_ATTRIBUTE_DEBUG_INFORMATION_FORMAT "dwarf-with-dsym"
    XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY "${_arg_DEVICE_FAMILY}"
  )
  while (_arg_XCODE_ATTRIBUTES)
    list (POP_FRONT _arg_XCODE_ATTRIBUTES _name _value)
    set_target_properties ("${target}" PROPERTIES "XCODE_ATTRIBUTE_${_name}" "${_value}")
  endwhile ()

  # actool is Xcode-only. Docker/Ninja ships without a catalog.
  # The simulators' CompileAssetCatalogVariant (ibtoold → CoreSimulator) fails on
  # these brandassets sets; a simulator does not need Assets.car.
  if (CMAKE_GENERATOR STREQUAL "Xcode" AND NOT CMAKE_OSX_SYSROOT MATCHES "[Ss]imulator")
    target_sources ("${target}" PRIVATE "${_arg_ASSETS}/Assets.xcassets")
    set_source_files_properties ("${_arg_ASSETS}/Assets.xcassets"
      PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    set_target_properties ("${target}" PROPERTIES
      XCODE_ATTRIBUTE_ASSETCATALOG_COMPILER_APPICON_NAME "AppIcon")
  endif ()
  if (CMAKE_GENERATOR STREQUAL "Xcode" AND DEFINED BENNUGD_DEVELOPMENT_TEAM AND NOT BENNUGD_DEVELOPMENT_TEAM STREQUAL "")
    set_target_properties ("${target}" PROPERTIES
      XCODE_ATTRIBUTE_DEVELOPMENT_TEAM "${BENNUGD_DEVELOPMENT_TEAM}"
      XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY "Apple Development"
      XCODE_ATTRIBUTE_CODE_SIGN_STYLE "Automatic"
    )
  else ()
    set_target_properties ("${target}" PROPERTIES
      XCODE_ATTRIBUTE_CODE_SIGNING_ALLOWED "NO"
      XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY ""
    )
  endif ()

  file (RELATIVE_PATH _assets "${CMAKE_SOURCE_DIR}" "${_arg_ASSETS}")
  add_custom_command (TARGET "${target}" POST_BUILD
    COMMAND chmod +x "$<TARGET_FILE:${target}>"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
      "${_arg_ASSETS}/contents"
      "$<TARGET_BUNDLE_DIR:${target}>"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      "${_arg_ASSETS}/key2joy.cfg"
      "$<TARGET_BUNDLE_DIR:${target}>/key2joy.cfg"
    COMMAND ${CMAKE_COMMAND} -E remove -f
      "$<TARGET_BUNDLE_DIR:${target}>/.gitkeep"
    COMMENT "Copy ${_assets}/contents into ${target}.app"
  )
endfunction ()
