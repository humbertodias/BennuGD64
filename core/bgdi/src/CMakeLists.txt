add_definitions (-D__BGDI__)
add_definitions (-DDEBUG)

include_directories (
  ../include
  ../../include
  ../../bgdrtm/include
)

if (BENNUGD_LIBRETRO)
  add_library ( bgdi STATIC main.c )
  target_compile_definitions ( bgdi PRIVATE SDL_MAIN_HANDLED=1 )
elseif (ANDROID)
  add_library ( bgdi SHARED main.c )
  set_target_properties ( bgdi PROPERTIES OUTPUT_NAME "main" )
else ()
  add_executable (
    bgdi
    main.c
  )
endif ()

if (PLATFORM_PSP OR PSP)
  target_sources (bgdi PRIVATE main_psp.c)
endif ()
if (PLATFORM_VITA OR VITA)
  target_sources (bgdi PRIVATE main_vita.c)
endif ()
if (CMAKE_SYSTEM_NAME STREQUAL "tvOS"
    OR CMAKE_C_COMPILER_TARGET MATCHES "tvos"
    OR CMAKE_OSX_SYSROOT MATCHES "AppleTV")
  target_sources (bgdi PRIVATE main_tvos.c)
endif ()
if (CMAKE_SYSTEM_NAME STREQUAL "iOS"
    OR CMAKE_C_COMPILER_TARGET MATCHES "iphone"
    OR CMAKE_OSX_SYSROOT MATCHES "iPhone")
  target_sources (bgdi PRIVATE main_ios.c)
endif ()
if (PLATFORM_PS3 OR PS3)
  target_sources (bgdi PRIVATE main_ps3.c)
endif ()
if (PLATFORM_PS4 OR PS4)
  target_sources (
    bgdi PRIVATE
    main_ps4.c
    ../../common/ps4_log.c
    ../../common/ps4_platform.c
  )
endif ()
if (PLATFORM_PS5 OR PS5)
  target_sources (
    bgdi PRIVATE
    main_ps5.c
    ../../common/ps5_log.c
    ../../common/ps5_platform.c
  )
endif ()
if (PLATFORM_XBOX360 OR XBOX360)
  target_sources (bgdi PRIVATE main_xbox360.c)
endif ()
if (PLATFORM_XBOX OR XBOX)
  target_sources (bgdi PRIVATE main_xbox.c)
endif ()
if (PLATFORM_PS2 OR PS2)
  set (_ps2sdk "$ENV{PS2SDK}")
  if (NOT _ps2sdk)
    set (_ps2sdk "$ENV{PS2DEV}/ps2sdk")
  endif ()
  set (_bin2c "")
  foreach ( _cand "${_ps2sdk}/bin/bin2c" "$ENV{PS2DEV}/bin/bin2c")
    if (EXISTS "${_cand}")
      set (_bin2c "${_cand}")
      break ()
    endif ()
  endforeach ()
  if (_bin2c STREQUAL "")
    message (FATAL_ERROR "bin2c not found (need USB IRX embedding)")
  endif ()
  set (_usbd "")
  set (_usbmass "")
  foreach ( _cand
      "${_ps2sdk}/iop/irx/usbd.irx"
      "${_ps2sdk}/ee/lib/usbd.irx"
  )
    if (EXISTS "${_cand}")
      set (_usbd "${_cand}")
      break ()
    endif ()
  endforeach ()
  foreach ( _cand
      "${_ps2sdk}/iop/irx/usbhdfsd.irx"
      "${_ps2sdk}/ee/lib/usbhdfsd.irx"
  )
    if (EXISTS "${_cand}")
      set (_usbmass "${_cand}")
      break ()
    endif ()
  endforeach ()
  if (_usbd STREQUAL "" OR _usbmass STREQUAL "")
    message (FATAL_ERROR "usbd.irx / usbhdfsd.irx not found under ${_ps2sdk}")
  endif ()
  add_custom_command (
    OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/usbd_irx.c"
    COMMAND "${_bin2c}" "${_usbd}" "${CMAKE_CURRENT_BINARY_DIR}/usbd_irx.c" usbd_irx
    DEPENDS "${_usbd}"
  )
  add_custom_command (
    OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/usb_mass_irx.c"
    COMMAND "${_bin2c}" "${_usbmass}" "${CMAKE_CURRENT_BINARY_DIR}/usb_mass_irx.c" usb_mass_irx
    DEPENDS "${_usbmass}"
  )
  target_sources (bgdi PRIVATE
    main_ps2.c
    "${CMAKE_CURRENT_BINARY_DIR}/usbd_irx.c"
    "${CMAKE_CURRENT_BINARY_DIR}/usb_mass_irx.c"
  )
  set_source_files_properties (
    "${CMAKE_CURRENT_BINARY_DIR}/usbd_irx.c"
    "${CMAKE_CURRENT_BINARY_DIR}/usb_mass_irx.c"
    PROPERTIES GENERATED TRUE
  )
endif ()
if (ANDROID)
  target_sources (bgdi PRIVATE main_android.c)
endif ()
if (NINTENDO_SWITCH)
  target_sources (bgdi PRIVATE main_switch.c)
endif ()
if (PLATFORM_DREAMCAST OR DREAMCAST)
  target_sources (bgdi PRIVATE main_dc.c pvr_dr_compat.c)
endif ()
if (PLATFORM_PANDORA OR OPENPANDORA)
  target_sources (bgdi PRIVATE main_pandora.c)
endif ()
if (PLATFORM_ZEEBO OR ZEEBO)
  target_sources (bgdi PRIVATE main_zeebo.c)
endif ()
if (NINTENDO_WII OR PLATFORM_WII)
  target_sources (bgdi PRIVATE main_wii.c main_wii_posix.c)
endif ()

if (WIN32 AND NOT PLATFORM_XBOX AND NOT XBOX AND NOT PLATFORM_XBOX360 AND NOT XBOX360)
  target_sources (bgdi PRIVATE main_win32.c)
endif ()

add_dependencies ( bgdi bennugd_git_header )

if (USE_LIBDES)
  target_link_libraries (
    bgdi
    bgdrtm
    ZLIB::ZLIB
    des
  )
else ()
  target_link_libraries (
    bgdi
    bgdrtm
    ZLIB::ZLIB
    OpenSSL::Crypto
  )
endif ()

if (NOT BENNUGD_LIBRETRO)
if (ANDROID)
  target_link_libraries (
    bgdi
    ${BENNUGD_SDL3_TARGET}
    android
    log
  )
  target_link_options ( bgdi PRIVATE "-Wl,--undefined=SDL_main" )
endif ()

if (NINTENDO_SWITCH)
  target_link_libraries (
    bgdi
    ${BENNUGD_SDL3_TARGET}
    "-Wl,--start-group"
    EGL
    glapi
    drm_nouveau
    nx
    m
    stdc++
    "-Wl,--end-group"
  )
endif ()

if (PLATFORM_DREAMCAST OR DREAMCAST)
  target_link_libraries (
    bgdi
    ${BENNUGD_SDL3_TARGET}
    m
    pthread
    GL
  )
endif ()

if (PLATFORM_PSP OR PSP)
  target_link_libraries (
    bgdi
    ${BENNUGD_SDL3_TARGET}
    ${BENNUGD_SDL3_MIXER_TARGET}
    psppower
    pspdebug
    pspsdk
    c
    pspuser
    pspkernel
    m
  )
endif ()

if (PLATFORM_VITA OR VITA)
  target_link_libraries (
    bgdi
    ${BENNUGD_SDL3_TARGET}
    ${BENNUGD_SDL3_MIXER_TARGET}
    ScePower_stub
    SceCtrl_stub
    m
  )
  if (COMMAND vita_create_self AND NOT BENNUGD_VITA_PACKAGE)
    vita_create_self (bgdi.self bgdi UNSAFE)
    vita_create_vpk (bennugd64.vpk BGDV00001 bgdi.self
      VERSION 01.00
      NAME BennuGD64
    )
  endif ()
endif ()

if (CMAKE_SYSTEM_NAME STREQUAL "tvOS")
  target_link_libraries (
    bgdi
    ${BENNUGD_SDL3_TARGET}
    ${BENNUGD_SDL3_MIXER_TARGET}
  )
  if (NOT BENNUGD_PACKAGE_VERSION)
    set (BENNUGD_PACKAGE_VERSION "dev")
  endif ()
  if (CMAKE_OSX_SYSROOT MATCHES "[Ss]imulator")
    set (BENNUGD_BUNDLE_SUPPORTED_PLATFORM "AppleTVSimulator")
  else ()
    set (BENNUGD_BUNDLE_SUPPORTED_PLATFORM "AppleTVOS")
  endif ()
  if (CMAKE_GENERATOR STREQUAL "Xcode")
    set (_tvos_plist "${CMAKE_SOURCE_DIR}/ports/tvos/assets/Info.plist")
  else ()
    configure_file (
      "${CMAKE_SOURCE_DIR}/ports/tvos/assets/Info.plist.in"
      "${CMAKE_CURRENT_BINARY_DIR}/Info.plist"
      @ONLY
    )
    set (_tvos_plist "${CMAKE_CURRENT_BINARY_DIR}/Info.plist")
  endif ()
  set_target_properties (bgdi PROPERTIES
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_GUI_IDENTIFIER "${BENNUGD_BUNDLE_IDENTIFIER}"
    MACOSX_BUNDLE_BUNDLE_VERSION "${BENNUGD_PACKAGE_VERSION}"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${BENNUGD_PACKAGE_VERSION}"
    MACOSX_BUNDLE_INFO_PLIST "${_tvos_plist}"
    XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "${BENNUGD_BUNDLE_IDENTIFIER}"
    XCODE_ATTRIBUTE_BENNUGD_BUNDLE_DISPLAY_NAME "${BENNUGD_BUNDLE_NAME}"
    XCODE_ATTRIBUTE_MARKETING_VERSION "${BENNUGD_PACKAGE_VERSION}"
    XCODE_ATTRIBUTE_CURRENT_PROJECT_VERSION "1"
    XCODE_ATTRIBUTE_SKIP_INSTALL "NO"
    XCODE_ATTRIBUTE_INSTALL_PATH "$(LOCAL_APPS_DIR)"
    XCODE_ATTRIBUTE_DEBUG_INFORMATION_FORMAT "dwarf-with-dsym"
    XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY "3"
  )
  # actool is Xcode-only. Docker/Ninja ships without a catalog.
  # appletvsimulator CompileAssetCatalogVariant (ibtoold → CoreSimulator)
  # fails on this brandassets set; Simulator does not need Assets.car.
  if (CMAKE_GENERATOR STREQUAL "Xcode" AND NOT CMAKE_OSX_SYSROOT MATCHES "[Ss]imulator")
    target_sources (bgdi PRIVATE
      ${CMAKE_SOURCE_DIR}/ports/tvos/assets/Assets.xcassets
    )
    set_source_files_properties (
      ${CMAKE_SOURCE_DIR}/ports/tvos/assets/Assets.xcassets
      PROPERTIES MACOSX_PACKAGE_LOCATION Resources
    )
    set_target_properties (bgdi PROPERTIES
      XCODE_ATTRIBUTE_ASSETCATALOG_COMPILER_APPICON_NAME "AppIcon"
    )
  endif ()
  if (CMAKE_GENERATOR STREQUAL "Xcode" AND DEFINED BENNUGD_DEVELOPMENT_TEAM AND NOT BENNUGD_DEVELOPMENT_TEAM STREQUAL "")
    set_target_properties (bgdi PROPERTIES
      XCODE_ATTRIBUTE_DEVELOPMENT_TEAM "${BENNUGD_DEVELOPMENT_TEAM}"
      XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY "Apple Development"
      XCODE_ATTRIBUTE_CODE_SIGN_STYLE "Automatic"
    )
  else ()
    set_target_properties (bgdi PROPERTIES
      XCODE_ATTRIBUTE_CODE_SIGNING_ALLOWED "NO"
      XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY ""
    )
  endif ()
  add_custom_command (TARGET bgdi POST_BUILD
    COMMAND chmod +x "$<TARGET_FILE:bgdi>"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
      "${CMAKE_SOURCE_DIR}/ports/tvos/assets/contents"
      "$<TARGET_BUNDLE_DIR:bgdi>"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      "${CMAKE_SOURCE_DIR}/ports/tvos/assets/key2joy.cfg"
      "$<TARGET_BUNDLE_DIR:bgdi>/key2joy.cfg"
    COMMAND ${CMAKE_COMMAND} -E remove -f
      "$<TARGET_BUNDLE_DIR:bgdi>/.gitkeep"
    COMMENT "Copy ports/tvos/assets/contents into bgdi.app"
  )
endif ()

if (CMAKE_SYSTEM_NAME STREQUAL "iOS")
  target_link_libraries (
    bgdi
    ${BENNUGD_SDL3_TARGET}
    ${BENNUGD_SDL3_MIXER_TARGET}
  )
  if (NOT BENNUGD_PACKAGE_VERSION)
    set (BENNUGD_PACKAGE_VERSION "dev")
  endif ()
  if (CMAKE_OSX_SYSROOT MATCHES "[Ss]imulator")
    set (BENNUGD_BUNDLE_SUPPORTED_PLATFORM "iPhoneSimulator")
  else ()
    set (BENNUGD_BUNDLE_SUPPORTED_PLATFORM "iPhoneOS")
  endif ()
  if (CMAKE_GENERATOR STREQUAL "Xcode")
    set (_ios_plist "${CMAKE_SOURCE_DIR}/ports/ios/assets/Info.plist")
  else ()
    configure_file (
      "${CMAKE_SOURCE_DIR}/ports/ios/assets/Info.plist.in"
      "${CMAKE_CURRENT_BINARY_DIR}/Info.plist"
      @ONLY
    )
    set (_ios_plist "${CMAKE_CURRENT_BINARY_DIR}/Info.plist")
  endif ()
  set_target_properties (bgdi PROPERTIES
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_GUI_IDENTIFIER "${BENNUGD_BUNDLE_IDENTIFIER}"
    MACOSX_BUNDLE_BUNDLE_VERSION "${BENNUGD_PACKAGE_VERSION}"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${BENNUGD_PACKAGE_VERSION}"
    MACOSX_BUNDLE_INFO_PLIST "${_ios_plist}"
    XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "${BENNUGD_BUNDLE_IDENTIFIER}"
    XCODE_ATTRIBUTE_BENNUGD_BUNDLE_DISPLAY_NAME "${BENNUGD_BUNDLE_NAME}"
    XCODE_ATTRIBUTE_MARKETING_VERSION "${BENNUGD_PACKAGE_VERSION}"
    XCODE_ATTRIBUTE_CURRENT_PROJECT_VERSION "1"
    XCODE_ATTRIBUTE_SKIP_INSTALL "NO"
    XCODE_ATTRIBUTE_INSTALL_PATH "$(LOCAL_APPS_DIR)"
    XCODE_ATTRIBUTE_DEBUG_INFORMATION_FORMAT "dwarf-with-dsym"
    XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY "1,2"
    XCODE_ATTRIBUTE_INFOPLIST_KEY_UILaunchScreen_Generation "YES"
  )
  # Same as tvOS: CompileAssetCatalogVariant for iphonesimulator fails
  # (ibtoold → CoreSimulator). Simulator does not need Assets.car.
  if (CMAKE_GENERATOR STREQUAL "Xcode" AND NOT CMAKE_OSX_SYSROOT MATCHES "[Ss]imulator")
    target_sources (bgdi PRIVATE
      ${CMAKE_SOURCE_DIR}/ports/ios/assets/Assets.xcassets
    )
    set_source_files_properties (
      ${CMAKE_SOURCE_DIR}/ports/ios/assets/Assets.xcassets
      PROPERTIES MACOSX_PACKAGE_LOCATION Resources
    )
    set_target_properties (bgdi PROPERTIES
      XCODE_ATTRIBUTE_ASSETCATALOG_COMPILER_APPICON_NAME "AppIcon"
    )
  endif ()
  if (CMAKE_GENERATOR STREQUAL "Xcode" AND DEFINED BENNUGD_DEVELOPMENT_TEAM AND NOT BENNUGD_DEVELOPMENT_TEAM STREQUAL "")
    set_target_properties (bgdi PROPERTIES
      XCODE_ATTRIBUTE_DEVELOPMENT_TEAM "${BENNUGD_DEVELOPMENT_TEAM}"
      XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY "Apple Development"
      XCODE_ATTRIBUTE_CODE_SIGN_STYLE "Automatic"
    )
  else ()
    set_target_properties (bgdi PROPERTIES
      XCODE_ATTRIBUTE_CODE_SIGNING_ALLOWED "NO"
      XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY ""
    )
  endif ()
  add_custom_command (TARGET bgdi POST_BUILD
    COMMAND chmod +x "$<TARGET_FILE:bgdi>"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
      "${CMAKE_SOURCE_DIR}/ports/ios/assets/contents"
      "$<TARGET_BUNDLE_DIR:bgdi>"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      "${CMAKE_SOURCE_DIR}/ports/ios/assets/key2joy.cfg"
      "$<TARGET_BUNDLE_DIR:bgdi>/key2joy.cfg"
    COMMAND ${CMAKE_COMMAND} -E remove -f
      "$<TARGET_BUNDLE_DIR:bgdi>/.gitkeep"
    COMMENT "Copy ports/ios/assets/contents into bgdi.app"
  )
endif ()

if (PLATFORM_PS2 OR PS2)
  target_link_libraries (
    bgdi
    ${BENNUGD_SDL3_TARGET}
    ${BENNUGD_SDL3_MIXER_TARGET}
    "-Wl,--start-group"
    gskit
    dmakit
    patches
    pad
    audsrv
    cdvd
    -ldebug
    ps2_drivers
    m
    "-Wl,--end-group"
  )
endif ()

if (PLATFORM_PS3 OR PS3)
  target_link_libraries (
    bgdi
    ${BENNUGD_SDL3_TARGET}
    ${BENNUGD_SDL3_MIXER_TARGET}
    "-Wl,--start-group"
    gcm_sys
    rsx
    sysutil
    io
    audio
    rt
    lv2
    m
    z
    "-Wl,--end-group"
  )
endif ()

if (PLATFORM_PS4 OR PS4)
  target_link_libraries (
    bgdi
    ${BENNUGD_SDL3_TARGET}
    ${BENNUGD_SDL3_MIXER_TARGET}
    c
    c++
    kernel
    pthread
    ScePad
    SceUserService
    SceVideoOut
    SceAudioOut
    SceSystemService
    m
  )
endif ()

if (PLATFORM_PS5 OR PS5)
  target_link_libraries (
    bgdi
    ${BENNUGD_SDL3_TARGET}
    ${BENNUGD_SDL3_MIXER_TARGET}
    pthread
    ScePad
    SceUserService
    SceVideoOut
    SceSystemService
    m
  )
  if (NOT BENNUGD_LIBRETRO)
    target_link_libraries (bgdi SceAudioOut)
  endif ()
endif ()

if (PLATFORM_XBOX360 OR XBOX360)
  target_link_libraries (
    bgdi
    ${BENNUGD_SDL3_TARGET}
    ${BENNUGD_SDL3_MIXER_TARGET}
    "-Wl,--start-group"
    Xbox360::Fat
    Xbox360::Xenon
    m
    "-Wl,--end-group"
  )
  add_custom_command (
    TARGET bgdi POST_BUILD
    COMMAND "${CMAKE_OBJCOPY}" -O elf32-powerpc --adjust-vma 0x80000000
      "$<TARGET_FILE:bgdi>" "${CMAKE_CURRENT_BINARY_DIR}/bgdi.elf32"
    COMMAND "${CMAKE_STRIP}" "${CMAKE_CURRENT_BINARY_DIR}/bgdi.elf32"
    BYPRODUCTS "${CMAKE_CURRENT_BINARY_DIR}/bgdi.elf32"
    COMMENT "Convert bgdi to a XeLL-loadable Xbox 360 ELF32"
  )
endif ()

if (PLATFORM_XBOX OR XBOX)
  target_link_libraries (
    bgdi
    ${BENNUGD_SDL3_TARGET}
    ${BENNUGD_SDL3_MIXER_TARGET}
    Xbox::Nxdk
  )
  if (DEFINED NXDK_DIR AND EXISTS "${NXDK_DIR}/tools/cxbe/cxbe")
    add_custom_command (
      TARGET bgdi POST_BUILD
      COMMAND "${NXDK_DIR}/tools/cxbe/cxbe"
        "-OUT:${CMAKE_CURRENT_BINARY_DIR}/default.xbe"
        "-TITLE:BennuGD64"
        "$<TARGET_FILE:bgdi>"
      BYPRODUCTS "${CMAKE_CURRENT_BINARY_DIR}/default.xbe"
      COMMENT "Convert bgdi.exe to default.xbe"
    )
  endif ()
endif ()

if (PLATFORM_PANDORA OR OPENPANDORA)
  target_link_libraries (
    bgdi
    ${BENNUGD_SDL3_TARGET}
    pthread
    dl
    m
    rt
    X11
    Xext
    Xrandr
    asound
    atomic
  )
endif ()

if (PLATFORM_ZEEBO OR ZEEBO)
  target_link_libraries (
    bgdi
    ${BENNUGD_SDL3_TARGET}
    ${BENNUGD_SDL3_MIXER_TARGET}
    m
  )
  target_link_options (bgdi PRIVATE "-Wl,--undefined=AEEMod_Load")
  if (NOT ZEEBO_ELF2MOD_X AND DEFINED ENV{ZEEBO_ELF2MOD_X})
    set (ZEEBO_ELF2MOD_X "$ENV{ZEEBO_ELF2MOD_X}")
  endif ()
  if (ZEEBO_ELF2MOD_X AND EXISTS "${ZEEBO_ELF2MOD_X}")
    # Qualcomm elf2mod.x. -EL matches the little-endian modules Zeebx loads.
    set (ZEEBO_ELF2MOD_X "${ZEEBO_ELF2MOD_X}" CACHE FILEPATH "Qualcomm elf2mod linker script" FORCE)
    target_link_options (bgdi PRIVATE
      "-nostartfiles"
      "-Wl,-EL"
      "-Wl,--entry=AEEMod_Load"
      "-Wl,--emit-relocs"
      "-Wl,-T,${ZEEBO_ELF2MOD_X}"
    )
  endif ()
endif ()

if (NINTENDO_WII OR PLATFORM_WII)
  target_link_libraries (
    bgdi
    ${BENNUGD_SDL3_TARGET}
    "-Wl,--start-group"
    wiiuse
    bte
    wiikeyboard
    aesnd
    fat
    ogc
    m
    "-Wl,--end-group"
  )
endif ()

if (EMSCRIPTEN)
  bennugd_emscripten_link (bgdi)
endif ()
if (BENNUGD_PS5_NATIVE_TITLE AND (PLATFORM_PS5 OR PS5))
  include ("${CMAKE_CURRENT_SOURCE_DIR}/../../../ports/ps5/cmake/native-title.cmake")
endif ()
endif ()

# bgdi-debug: the same interpreter with the IDE integrations (--debug, --embedded).
# It links the IDE copies of the few runtime and module sources that change with them
# (cmake/IdeVariant.cmake) ahead of the libraries that bgdi uses unchanged.
if (BENNUGD_IDE_DEFINITIONS)
  get_target_property (_bgdi_sources bgdi SOURCES)
  get_target_property (_bgdi_libraries bgdi LINK_LIBRARIES)
  add_executable (bgdi-debug ${_bgdi_sources})
  bennugd_link_ide_objects (bgdi-debug)
  target_compile_definitions (bgdi-debug PRIVATE ${BENNUGD_IDE_DEFINITIONS})
  target_link_libraries (bgdi-debug ${_bgdi_libraries})
  add_dependencies (bgdi-debug bennugd_git_header)
  if (EMSCRIPTEN)
    bennugd_emscripten_link (bgdi-debug)
  endif ()
endif ()
