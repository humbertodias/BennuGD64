# SDL3 patches shared by single-process bare-metal ports (Xbox 360, Zeebo), applied to a
# fresh checkout from their cmake/deps.cmake.

function (bennugd_sdl_bare_metal sdl_dir)
  # libXenon and Zeebo newlib are single-process bare-metal environments.
  # SDL's generic no-thread primitives are sufficient.
  set (_xbox360_sdl_cmake "${sdl_dir}/CMakeLists.txt")
  file (READ "${_xbox360_sdl_cmake}" _xbox360_sdl_cmake_text)
  set (_xbox360_sdl_cmake_original "${_xbox360_sdl_cmake_text}")
  string (REPLACE
    "if(EMSCRIPTEN OR NGAGE)"
    "if(EMSCRIPTEN OR NGAGE OR XBOX360 OR ZEEBO)"
    _xbox360_sdl_cmake_text "${_xbox360_sdl_cmake_text}")
  string (REPLACE
    "if(EMSCRIPTEN OR NGAGE OR XBOX360)"
    "if(EMSCRIPTEN OR NGAGE OR XBOX360 OR ZEEBO)"
    _xbox360_sdl_cmake_text "${_xbox360_sdl_cmake_text}")
  if (NOT _xbox360_sdl_cmake_text STREQUAL _xbox360_sdl_cmake_original)
    file (WRITE "${_xbox360_sdl_cmake}" "${_xbox360_sdl_cmake_text}")
  endif ()
  set (_xbox360_dynapi "${sdl_dir}/src/dynapi/SDL_dynapi.h")
  file (READ "${_xbox360_dynapi}" _xbox360_dynapi_text)
  set (_xbox360_dynapi_original "${_xbox360_dynapi_text}")
  string (REPLACE
    "#if defined(__XBOX360__)\n#define SDL_DYNAMIC_API 0\n#endif\n\n#ifdef SDL_DYNAMIC_API // Tried to force it on the command line?"
    "#ifdef SDL_DYNAMIC_API // Tried to force it on the command line?"
    _xbox360_dynapi_text "${_xbox360_dynapi_text}")
  string (REPLACE
    "#if defined(SDL_PLATFORM_PRIVATE) // probably not useful on private platforms."
    "#if defined(__XBOX360__) || defined(__ZEEBO__)\n#define SDL_DYNAMIC_API 0\n#elif defined(SDL_PLATFORM_PRIVATE) // probably not useful on private platforms."
    _xbox360_dynapi_text "${_xbox360_dynapi_text}")
  if (NOT _xbox360_dynapi_text STREQUAL _xbox360_dynapi_original)
    file (WRITE "${_xbox360_dynapi}" "${_xbox360_dynapi_text}")
  endif ()
endfunction ()
