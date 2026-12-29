include ("${CMAKE_SOURCE_DIR}/ports/shared/cmake/HostDemos.cmake")

find_program (BENNUGD_GRADLE gradle NO_CMAKE_FIND_ROOT_PATH REQUIRED)
set (_android_dcb_dir "${CMAKE_CURRENT_BINARY_DIR}/android-demos")
bennugd_compile_demos ("${_android_dcb_dir}" _android_dcbs)
bennugd_package_icon (android-mdpi.png _android_icon)
set (_android_icons "")
if (_android_icon)
  set (_android_icons "${BENNUGD_PACKAGE_ICONS}")
endif ()
set (_android_apk "${CMAKE_CURRENT_BINARY_DIR}/${BENNUGD_PKG_NAME}.apk")
set (_android_work "${CMAKE_CURRENT_BINARY_DIR}/gradle-app")
set (_android_jni "${_android_work}/app/src/main/jniLibs/arm64-v8a")
set (_android_project "${CMAKE_CURRENT_LIST_DIR}/../packaging/gradle")
set (_android_script "${CMAKE_CURRENT_LIST_DIR}/assemble-apk.cmake")
set (_android_sdl_java "${sdl3_SOURCE_DIR}/android-project/app/src/main/java")
string (REGEX REPLACE "^android-" "" _android_api "${ANDROID_PLATFORM}")
file (GLOB_RECURSE _android_inputs CONFIGURE_DEPENDS
  "${_android_project}/*.gradle" "${_android_project}/*.properties" "${_android_project}/app/src/*"
  "${_android_sdl_java}/*.java")
file (GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/android-inputs.txt"
  CONTENT "${_android_inputs}\n${_android_dcbs}\n")
add_custom_command (OUTPUT "${_android_apk}"
  BYPRODUCTS "${_android_jni}/libmain.so" "${_android_jni}/libSDL3.so" "${_android_jni}/libc++_shared.so"
  COMMAND "${CMAKE_COMMAND}"
    "-DAPK=${_android_apk}" "-DWORK=${_android_work}" "-DPROJECT_DIR=${_android_project}"
    "-DGRADLE=${BENNUGD_GRADLE}" "-DNDK=${CMAKE_ANDROID_NDK}" "-DAPI=${_android_api}"
    "-DCOMPILE_SDK=${BENNUGD_PIN_ANDROID_COMPILE_SDK}" "-DBUILD_TOOLS=${BENNUGD_PIN_ANDROID_BUILD_TOOLS}"
    "-DMAIN=$<TARGET_FILE:bgdi>" "-DSDL=$<TARGET_FILE:${BENNUGD_SDL3_TARGET}>"
    "-DSDL_JAVA=${_android_sdl_java}"
    "-DSDL_BUILD=${sdl3_BINARY_DIR}" "-DDEMOS=${_android_dcbs}"
    "-DHELLO=${_android_dcbs_MAIN}"
    "-DTITLE=${BENNUGD_PACKAGE_TITLE}" "-DID=${BENNUGD_PACKAGE_ID}" "-DICONS=${_android_icons}"
    -P "${_android_script}"
  DEPENDS bgdi ${BENNUGD_SDL3_TARGET} ${_android_dcbs} ${_android_icon} ${_android_dcbs_MAIN} ${_android_inputs} "${_android_script}"
    "${CMAKE_CURRENT_BINARY_DIR}/android-inputs.txt"
  COMMENT "Assembling ${BENNUGD_PKG_NAME}.apk"
  VERBATIM
)
add_custom_target (android_package ALL DEPENDS "${_android_apk}")
install (FILES "${_android_apk}" DESTINATION .)
install (DIRECTORY "${_android_jni}/" DESTINATION . FILES_MATCHING PATTERN "*.so")
