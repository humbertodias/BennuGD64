/*
 * Compile-time capability flags for homebrew / sandboxed ports.
 * Prefer these over growing per-file lists of TARGET_* / __PSP__ tests.
 */

#ifndef __BGD_PLATFORM_H
#define __BGD_PLATFORM_H

#if defined(__EMSCRIPTEN__) || defined(TARGET_EMSCRIPTEN) \
 || defined(__SWITCH__) || defined(TARGET_SWITCH) \
 || defined(_arch_dreamcast) || defined(TARGET_DC) \
 || defined(__PSP__) || defined(TARGET_PSP) \
 || defined(__vita__) || defined(TARGET_VITA) \
 || defined(TARGET_TVOS) || defined(TARGET_IOS) \
 || defined(__wii__) || defined(TARGET_WII) \
 || defined(TARGET_PS2) || defined(TARGET_PS3) || defined(__PS3__) \
 || defined(TARGET_PS4) || defined(__ORBIS__) || defined(__PS4__) \
 || defined(TARGET_PS5) || defined(__PS5__) || defined(__PROSPERO__) \
 || defined(TARGET_XBOX360) || defined(__XBOX360__) || defined(TARGET_XBOX) || defined(__XBOX__) \
 || defined(TARGET_ZEEBO) \
 || defined(TARGET_LIBRETRO)
#define BGD_NO_PROCESS_SPAWN 1
#endif

#if defined(__wasi__) || defined(TARGET_WASI) \
 || defined(__SWITCH__) || defined(TARGET_SWITCH) \
 || defined(_arch_dreamcast) || defined(TARGET_DC) \
 || defined(__PSP__) || defined(TARGET_PSP) \
 || defined(__vita__) || defined(TARGET_VITA) \
 || defined(TARGET_TVOS) || defined(TARGET_IOS) \
 || defined(__wii__) || defined(TARGET_WII) \
 || defined(TARGET_PS2) || defined(TARGET_PS3) || defined(__PS3__) \
 || defined(TARGET_PS4) || defined(__ORBIS__) || defined(__PS4__) \
 || defined(TARGET_PS5) || defined(__PS5__) || defined(__PROSPERO__) \
 || defined(TARGET_XBOX360) || defined(__XBOX360__) || defined(TARGET_XBOX) || defined(__XBOX__) \
 || defined(TARGET_ZEEBO)
#define BGD_NO_DLOPEN 1
#endif

#if defined(TARGET_SWITCH) || defined(TARGET_DC) || defined(TARGET_PSP) \
 || defined(TARGET_VITA) || defined(TARGET_TVOS) || defined(TARGET_IOS) || defined(TARGET_WII) || defined(TARGET_PS2) \
 || defined(TARGET_PS3) || defined(TARGET_PS4) || defined(TARGET_PS5) || defined(TARGET_XBOX360) \
 || defined(TARGET_XBOX) || defined(TARGET_ZEEBO) \
 || defined(__SWITCH__) || defined(_arch_dreamcast) || defined(__PSP__) \
 || defined(__vita__) || defined(__wii__) || defined(__PS3__) \
 || defined(__ORBIS__) || defined(__PS4__) || defined(__PS5__) || defined(__PROSPERO__) || defined(__XBOX360__) \
 || defined(__XBOX__)
#define BGD_NO_UTSNAME 1
#endif

#if defined(TARGET_MAC) || defined(TARGET_BEOS) || defined(TARGET_ANDROID) \
 || defined(TARGET_SWITCH) || defined(TARGET_DC) || defined(TARGET_PSP) \
 || defined(TARGET_VITA) || defined(TARGET_TVOS) || defined(TARGET_IOS) || defined(TARGET_WII) || defined(TARGET_PS2) \
 || defined(TARGET_PS3) || defined(TARGET_PS4) || defined(TARGET_PS5) || defined(TARGET_XBOX360) || defined(TARGET_XBOX) \
 || defined(TARGET_ZEEBO)
#define BGD_GLOB_NO_PERIOD 1
#endif

#if defined(TARGET_MAC) || defined(TARGET_WII) || defined(TARGET_EMSCRIPTEN) \
 || defined(TARGET_SWITCH) || defined(TARGET_DC) || defined(TARGET_PSP) \
 || defined(TARGET_VITA) || defined(TARGET_TVOS) || defined(TARGET_IOS) || defined(TARGET_PANDORA) || defined(TARGET_PS2) \
 || defined(TARGET_PS3) || defined(TARGET_PS4) || defined(TARGET_PS5) || defined(TARGET_XBOX360) || defined(TARGET_XBOX) \
 || defined(TARGET_ZEEBO) \
 || defined(TARGET_LIBRETRO)
#define BGD_NO_SYSINFO_MEM 1
#endif

#if defined(__EMSCRIPTEN__) || defined(TARGET_EMSCRIPTEN)
#define BGD_NO_SDL_DELAY 1
#endif

#if defined(__EMSCRIPTEN__) || defined(TARGET_EMSCRIPTEN) \
 || defined(__ANDROID__) || defined(TARGET_ANDROID) \
 || defined(__SWITCH__) || defined(TARGET_SWITCH) \
 || defined(_arch_dreamcast) || defined(TARGET_DC) \
 || defined(__PSP__) || defined(TARGET_PSP) \
 || defined(__vita__) || defined(TARGET_VITA) \
 || defined(TARGET_TVOS) || defined(TARGET_IOS) \
 || defined(__wii__) || defined(TARGET_WII) \
 || defined(TARGET_PANDORA) || defined(TARGET_PS2) \
 || defined(TARGET_PS3) || defined(__PS3__) \
 || defined(TARGET_PS4) || defined(__ORBIS__) || defined(__PS4__) \
 || defined(TARGET_PS5) || defined(__PS5__) || defined(__PROSPERO__) \
 || defined(TARGET_XBOX360) || defined(__XBOX360__) || defined(TARGET_XBOX) || defined(__XBOX__) \
 || defined(TARGET_ZEEBO)
#define BGD_STANDALONE_INTERPRETER 1
#endif

/* The folder a console port reads and writes at run time (ux0:/data/<dir>/,
 * sd:/apps/<dir>/...): the package's name, BENNUGD_PACKAGE_NAME, which
 * CMakeLists.txt defines for consoles. */
#ifndef BGD_PACKAGE_DIR
#define BGD_PACKAGE_DIR "bennugd64"
#endif

#endif
