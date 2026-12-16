# Prepare the SDL sources before add_subdirectory() on first population.
function (bennugd_prepare_nxdk_sdl sdl_source_dir)
  # SDL forces UNICODE before windows.h; nxdk only ships ANSI WinAPI aliases.
  set (_xbox_sdl_windows "${sdl_source_dir}/src/core/windows/SDL_windows.h")
  if (EXISTS "${_xbox_sdl_windows}")
    # Replace the full Windows core header/helpers with nxdk-safe stubs.
    file (COPY "${CMAKE_SOURCE_DIR}/ports/xbox/src/sdl/SDL_windows.h"
          DESTINATION "${sdl_source_dir}/src/core/windows")
    file (COPY "${CMAKE_SOURCE_DIR}/ports/xbox/src/sdl/SDL_windows.c"
          DESTINATION "${sdl_source_dir}/src/core/windows")
  endif ()
  # Stub subsystems that hardcode desktop WinAPI / Unicode.
  set (_xbox_sdl_copies
    "src/filesystem/windows/SDL_sysfsops.c|ports/xbox/src/sdl/SDL_sysfsops.c"
    "src/filesystem/windows/SDL_sysfilesystem.c|ports/xbox/src/sdl/SDL_sysfilesystem.c"
    "src/timer/windows/SDL_systimer.c|ports/xbox/src/sdl/SDL_systimer.c"
    "src/time/windows/SDL_systime.c|ports/xbox/src/sdl/SDL_systime.c"
    "src/locale/windows/SDL_syslocale.c|ports/xbox/src/sdl/SDL_syslocale.c"
    "src/power/windows/SDL_syspower.c|ports/xbox/src/sdl/SDL_syspower.c"
    "src/loadso/windows/SDL_sysloadso.c|ports/xbox/src/sdl/SDL_sysloadso.c"
    "src/misc/windows/SDL_sysurl.c|ports/xbox/src/sdl/SDL_sysurl.c"
  )
  foreach (_xbox_pair ${_xbox_sdl_copies})
    string (REPLACE "|" ";" _xbox_pair_list "${_xbox_pair}")
    list (GET _xbox_pair_list 0 _xbox_dst_rel)
    list (GET _xbox_pair_list 1 _xbox_src_rel)
    set (_xbox_dst "${sdl_source_dir}/${_xbox_dst_rel}")
    set (_xbox_src "${CMAKE_SOURCE_DIR}/${_xbox_src_rel}")
    if (EXISTS "${_xbox_src}" AND EXISTS "${_xbox_dst}")
      configure_file ("${_xbox_src}" "${_xbox_dst}" COPYONLY)
    endif ()
  endforeach ()
  # Silence unused desktop-only core sources pulled by sdl_glob_sources.
  foreach (_xbox_empty SDL_hid.c SDL_immdevice.c SDL_xinput.c pch.c)
    if (EXISTS "${sdl_source_dir}/src/core/windows/${_xbox_empty}")
      configure_file ("${CMAKE_SOURCE_DIR}/ports/xbox/src/sdl/SDL_windows_empty.c"
        "${sdl_source_dir}/src/core/windows/${_xbox_empty}" COPYONLY)
    endif ()
  endforeach ()
  foreach (_xbox_empty_cpp SDL_gameinput.cpp pch_cpp.cpp)
    if (EXISTS "${sdl_source_dir}/src/core/windows/${_xbox_empty_cpp}")
      file (WRITE "${sdl_source_dir}/src/core/windows/${_xbox_empty_cpp}"
        "// Empty stub for nxdk\n")
    endif ()
  endforeach ()
  # Do not link desktop Win32 import libs that nxdk does not provide.
  set (_xbox_sdl_cmake "${sdl_source_dir}/CMakeLists.txt")
  if (EXISTS "${_xbox_sdl_cmake}")
    file (READ "${_xbox_sdl_cmake}" _xbox_sdl_cmake_txt)
    if (NOT _xbox_sdl_cmake_txt MATCHES "BENNUGD_XBOX_NO_WIN32_LIBS")
      string (REPLACE
"  sdl_link_dependency(base LIBS kernel32 user32 gdi32 winmm imm32 ole32 oleaut32 version uuid advapi32 setupapi shell32)"
"  # BENNUGD_XBOX_NO_WIN32_LIBS
  if(NOT NXDK)
    sdl_link_dependency(base LIBS kernel32 user32 gdi32 winmm imm32 ole32 oleaut32 version uuid advapi32 setupapi shell32)
  endif()"
        _xbox_sdl_cmake_txt "${_xbox_sdl_cmake_txt}")
      file (WRITE "${_xbox_sdl_cmake}" "${_xbox_sdl_cmake_txt}")
    endif ()
  endif ()
endfunction ()

# Refresh the NXDK stubs and fixes even when FetchContent is already populated.
function (bennugd_refresh_nxdk_sdl sdl_source_dir)
  file (COPY "${CMAKE_SOURCE_DIR}/ports/xbox/src/sdl/SDL_windows.h"
        DESTINATION "${sdl_source_dir}/src/core/windows")
  file (COPY "${CMAKE_SOURCE_DIR}/ports/xbox/src/sdl/SDL_windows.c"
        DESTINATION "${sdl_source_dir}/src/core/windows")
  # Static XBE: disable SDL dynamic API jump table.
  set (_xbox_dynapi "${sdl_source_dir}/src/dynapi/SDL_dynapi.h")
  if (EXISTS "${_xbox_dynapi}")
    file (READ "${_xbox_dynapi}" _xbox_dynapi_txt)
    if (NOT _xbox_dynapi_txt MATCHES "BENNUGD_XBOX_NO_DYNAPI")
      string (REPLACE
"elif defined(SDL_PLATFORM_VITA)
#define SDL_DYNAMIC_API 0 // vitasdk doesn't support dynamic linking
#elif defined(SDL_PLATFORM_3DS)"
"elif defined(SDL_PLATFORM_VITA)
#define SDL_DYNAMIC_API 0 // vitasdk doesn't support dynamic linking
#elif defined(NXDK) || defined(__XBOX__) || defined(TARGET_XBOX)
#define SDL_DYNAMIC_API 0 /* BENNUGD_XBOX_NO_DYNAPI */
#elif defined(SDL_PLATFORM_3DS)"
        _xbox_dynapi_txt "${_xbox_dynapi_txt}")
      file (WRITE "${_xbox_dynapi}" "${_xbox_dynapi_txt}")
    endif ()
  endif ()
  # Avoid desktop WinAPI RAM/mouse queries that nxdk does not provide.
  set (_xbox_cpuinfo "${sdl_source_dir}/src/cpuinfo/SDL_cpuinfo.c")
  if (EXISTS "${_xbox_cpuinfo}")
    file (READ "${_xbox_cpuinfo}" _xbox_cpuinfo_txt)
    if (NOT _xbox_cpuinfo_txt MATCHES "BENNUGD_XBOX_SYSTEM_RAM")
      string (REPLACE
"#if defined(SDL_PLATFORM_WINDOWS)
        if (SDL_SystemRAM <= 0) {
            MEMORYSTATUSEX stat;
            stat.dwLength = sizeof(stat);
            if (GlobalMemoryStatusEx(&stat)) {
                SDL_SystemRAM = (int)(stat.ullTotalPhys / (1024 * 1024));
            }
        }
#endif"
"#if defined(SDL_PLATFORM_WINDOWS) && !defined(NXDK)
        if (SDL_SystemRAM <= 0) {
            MEMORYSTATUSEX stat;
            stat.dwLength = sizeof(stat);
            if (GlobalMemoryStatusEx(&stat)) {
                SDL_SystemRAM = (int)(stat.ullTotalPhys / (1024 * 1024));
            }
        }
#elif defined(NXDK)
        if (SDL_SystemRAM <= 0) {
            SDL_SystemRAM = 64; /* BENNUGD_XBOX_SYSTEM_RAM */
        }
#endif"
        _xbox_cpuinfo_txt "${_xbox_cpuinfo_txt}")
      file (WRITE "${_xbox_cpuinfo}" "${_xbox_cpuinfo_txt}")
    endif ()
  endif ()
  set (_xbox_mouse "${sdl_source_dir}/src/events/SDL_mouse.c")
  if (EXISTS "${_xbox_mouse}")
    file (READ "${_xbox_mouse}" _xbox_mouse_txt)
    if (NOT _xbox_mouse_txt MATCHES "BENNUGD_XBOX_MOUSE_CLICK")
      string (REPLACE
"#if defined(SDL_PLATFORM_WIN32) || defined(SDL_PLATFORM_WINGDK)
        mouse->double_click_time = GetDoubleClickTime();
#else
        mouse->double_click_time = 500;
#endif"
"#if (defined(SDL_PLATFORM_WIN32) || defined(SDL_PLATFORM_WINGDK)) && !defined(NXDK)
        mouse->double_click_time = GetDoubleClickTime();
#else
        mouse->double_click_time = 500; /* BENNUGD_XBOX_MOUSE_CLICK */
#endif"
        _xbox_mouse_txt "${_xbox_mouse_txt}")
      file (WRITE "${_xbox_mouse}" "${_xbox_mouse_txt}")
    endif ()
  endif ()
  # Skip desktop process/console WinAPI on nxdk.
  set (_xbox_sdl_c "${sdl_source_dir}/src/SDL.c")
  if (EXISTS "${_xbox_sdl_c}")
    file (READ "${_xbox_sdl_c}" _xbox_sdl_c_txt)
    if (NOT _xbox_sdl_c_txt MATCHES "BENNUGD_XBOX_EXIT_PROCESS")
      string (REPLACE
"#if defined(SDL_PLATFORM_WINDOWS)
    /* \"if you do not know the state of all threads in your process, it is
       better to call TerminateProcess than ExitProcess\"
       https://msdn.microsoft.com/en-us/library/windows/desktop/ms682658(v=vs.85).aspx */
    TerminateProcess(GetCurrentProcess(), exitcode);
    /* MingW doesn't have TerminateProcess marked as noreturn, so add an
       ExitProcess here that will never be reached but make MingW happy. */
    ExitProcess(exitcode);
#elif defined(SDL_PLATFORM_EMSCRIPTEN)"
"#if defined(SDL_PLATFORM_WINDOWS) && !defined(NXDK) /* BENNUGD_XBOX_EXIT_PROCESS */
    /* \"if you do not know the state of all threads in your process, it is
       better to call TerminateProcess than ExitProcess\"
       https://msdn.microsoft.com/en-us/library/windows/desktop/ms682658(v=vs.85).aspx */
    TerminateProcess(GetCurrentProcess(), exitcode);
    /* MingW doesn't have TerminateProcess marked as noreturn, so add an
       ExitProcess here that will never be reached but make MingW happy. */
    ExitProcess(exitcode);
#elif defined(SDL_PLATFORM_EMSCRIPTEN)"
        _xbox_sdl_c_txt "${_xbox_sdl_c_txt}")
      file (WRITE "${_xbox_sdl_c}" "${_xbox_sdl_c_txt}")
    endif ()
    if (NOT _xbox_sdl_c_txt MATCHES "BENNUGD_XBOX_HELPER_WINDOW")
      file (READ "${_xbox_sdl_c}" _xbox_sdl_c_txt)
      string (REPLACE
"#ifdef SDL_PLATFORM_WINDOWS
extern bool SDL_HelperWindowCreate(void);
extern void SDL_HelperWindowDestroy(void);
#endif"
"#if defined(SDL_PLATFORM_WINDOWS) && !defined(NXDK) /* BENNUGD_XBOX_HELPER_WINDOW */
extern bool SDL_HelperWindowCreate(void);
extern void SDL_HelperWindowDestroy(void);
#endif"
        _xbox_sdl_c_txt "${_xbox_sdl_c_txt}")
      string (REPLACE
"#ifdef SDL_PLATFORM_WINDOWS
    if (flags & (SDL_INIT_HAPTIC | SDL_INIT_JOYSTICK)) {
        if (!SDL_HelperWindowCreate()) {
            goto quit_and_error;
        }
    }
#endif"
"#if defined(SDL_PLATFORM_WINDOWS) && !defined(NXDK) /* BENNUGD_XBOX_HELPER_WINDOW */
    if (flags & (SDL_INIT_HAPTIC | SDL_INIT_JOYSTICK)) {
        if (!SDL_HelperWindowCreate()) {
            goto quit_and_error;
        }
    }
#endif"
        _xbox_sdl_c_txt "${_xbox_sdl_c_txt}")
      string (REPLACE
"#ifdef SDL_PLATFORM_WINDOWS
    SDL_HelperWindowDestroy();
#endif"
"#if defined(SDL_PLATFORM_WINDOWS) && !defined(NXDK) /* BENNUGD_XBOX_HELPER_WINDOW */
    SDL_HelperWindowDestroy();
#endif"
        _xbox_sdl_c_txt "${_xbox_sdl_c_txt}")
      file (WRITE "${_xbox_sdl_c}" "${_xbox_sdl_c_txt}")
    endif ()
  endif ()
  set (_xbox_sdl_log "${sdl_source_dir}/src/SDL_log.c")
  if (EXISTS "${_xbox_sdl_log}")
    file (READ "${_xbox_sdl_log}" _xbox_sdl_log_txt)
    if (NOT _xbox_sdl_log_txt MATCHES "BENNUGD_XBOX_LOG")
      string (REPLACE
"#if defined(SDL_PLATFORM_WINDOWS)
    // Way too many allocations here, urgh"
"#if defined(SDL_PLATFORM_WINDOWS) && !defined(NXDK) /* BENNUGD_XBOX_LOG */
    // Way too many allocations here, urgh"
        _xbox_sdl_log_txt "${_xbox_sdl_log_txt}")
      string (REPLACE
"#if defined(SDL_PLATFORM_WIN32) && !defined(SDL_PLATFORM_GDK)"
"#if defined(SDL_PLATFORM_WIN32) && !defined(SDL_PLATFORM_GDK) && !defined(NXDK)"
        _xbox_sdl_log_txt "${_xbox_sdl_log_txt}")
      file (WRITE "${_xbox_sdl_log}" "${_xbox_sdl_log_txt}")
    endif ()
  endif ()
  set (_xbox_sdl_copies
    "src/filesystem/windows/SDL_sysfsops.c|ports/xbox/src/sdl/SDL_sysfsops.c"
    "src/filesystem/windows/SDL_sysfilesystem.c|ports/xbox/src/sdl/SDL_sysfilesystem.c"
    "src/timer/windows/SDL_systimer.c|ports/xbox/src/sdl/SDL_systimer.c"
    "src/time/windows/SDL_systime.c|ports/xbox/src/sdl/SDL_systime.c"
    "src/locale/windows/SDL_syslocale.c|ports/xbox/src/sdl/SDL_syslocale.c"
    "src/power/windows/SDL_syspower.c|ports/xbox/src/sdl/SDL_syspower.c"
    "src/loadso/windows/SDL_sysloadso.c|ports/xbox/src/sdl/SDL_sysloadso.c"
    "src/misc/windows/SDL_sysurl.c|ports/xbox/src/sdl/SDL_sysurl.c"
    "src/process/windows/SDL_windowsprocess.c|ports/xbox/src/sdl/SDL_windowsprocess.c"
    "src/main/windows/SDL_sysmain_runapp.c|ports/xbox/src/sdl/SDL_sysmain_runapp.c"
    "src/thread/windows/SDL_systhread.c|ports/xbox/src/sdl/SDL_systhread.c"
  )
  foreach (_xbox_pair ${_xbox_sdl_copies})
    string (REPLACE "|" ";" _xbox_pair_list "${_xbox_pair}")
    list (GET _xbox_pair_list 0 _xbox_dst_rel)
    list (GET _xbox_pair_list 1 _xbox_src_rel)
    set (_xbox_dst "${sdl_source_dir}/${_xbox_dst_rel}")
    set (_xbox_src "${CMAKE_SOURCE_DIR}/${_xbox_src_rel}")
    if (EXISTS "${_xbox_src}" AND EXISTS "${_xbox_dst}")
      configure_file ("${_xbox_src}" "${_xbox_dst}" COPYONLY)
    endif ()
  endforeach ()
  foreach (_xbox_empty SDL_hid.c SDL_immdevice.c SDL_xinput.c pch.c)
    if (EXISTS "${sdl_source_dir}/src/core/windows/${_xbox_empty}")
      configure_file ("${CMAKE_SOURCE_DIR}/ports/xbox/src/sdl/SDL_windows_empty.c"
        "${sdl_source_dir}/src/core/windows/${_xbox_empty}" COPYONLY)
    endif ()
  endforeach ()
  foreach (_xbox_empty_cpp SDL_gameinput.cpp pch_cpp.cpp)
    if (EXISTS "${sdl_source_dir}/src/core/windows/${_xbox_empty_cpp}")
      file (WRITE "${sdl_source_dir}/src/core/windows/${_xbox_empty_cpp}"
        "// Empty stub for nxdk\n")
    endif ()
  endforeach ()
  set (_xbox_sdl_cmake "${sdl_source_dir}/CMakeLists.txt")
  if (EXISTS "${_xbox_sdl_cmake}")
    file (READ "${_xbox_sdl_cmake}" _xbox_sdl_cmake_txt)
    if (NOT _xbox_sdl_cmake_txt MATCHES "BENNUGD_XBOX_NO_WIN32_LIBS")
      string (REPLACE
"  sdl_link_dependency(base LIBS kernel32 user32 gdi32 winmm imm32 ole32 oleaut32 version uuid advapi32 setupapi shell32)"
"  # BENNUGD_XBOX_NO_WIN32_LIBS
  if(NOT NXDK)
    sdl_link_dependency(base LIBS kernel32 user32 gdi32 winmm imm32 ole32 oleaut32 version uuid advapi32 setupapi shell32)
  endif()"
        _xbox_sdl_cmake_txt "${_xbox_sdl_cmake_txt}")
      file (WRITE "${_xbox_sdl_cmake}" "${_xbox_sdl_cmake_txt}")
    endif ()
  endif ()
endfunction ()
