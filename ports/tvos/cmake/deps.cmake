# Dependencies on tvOS: included by cmake/FetchDeps.cmake, which calls the
# bennugd_deps_* macros defined here at the matching step (in its scope).

macro (bennugd_deps_sdl3_options)
  set (SDL_OPENGL OFF CACHE BOOL "" FORCE)
  set (SDL_OPENGLES OFF CACHE BOOL "" FORCE)
  set (SDL_HIDAPI OFF CACHE BOOL "" FORCE)
  set (SDL_VIRTUAL_JOYSTICK OFF CACHE BOOL "" FORCE)
endmacro ()

macro (bennugd_deps_sdl3_target)
  # Docker AppleTVOS.sdk is iPhoneOS.sdk retargeted: Metal declares
  # MTLFeatureSet_tvOS_GPUFamily1_* but omits GPUFamily2_v1 (value 30003).
  # Apple3 is the same 16384-tex path as GPUFamily2 (Apple TV 4K / A10X).
  set (_metal_m "${sdl3_SOURCE_DIR}/src/render/metal/SDL_render_metal.m")
  if (EXISTS "${_metal_m}")
    file (READ "${_metal_m}" _metal_txt)
    if (_metal_txt MATCHES "supportsFeatureSet:MTLFeatureSet_tvOS_GPUFamily2_v1")
      string (REPLACE
        "if ([mtldevice supportsFeatureSet:MTLFeatureSet_tvOS_GPUFamily2_v1])"
        "if ([mtldevice supportsFamily:MTLGPUFamilyApple3])"
        _metal_txt "${_metal_txt}")
      file (WRITE "${_metal_m}" "${_metal_txt}")
    endif ()
  endif ()
endmacro ()
