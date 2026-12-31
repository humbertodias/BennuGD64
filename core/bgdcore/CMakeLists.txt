# bgdcore: the engine as plain C functions (bgc_*), see include/bgc.h.
# Static where the modules are, and shared with them (STATIC_MODULES off):
# it keeps state (the strings, the handles), which every module and bgdrtm
# must share, and a static library would give each shared module a copy.
add_library (bgdcore ${MODULES} src/bgc_math.c src/bgc_mathi.c src/bgc_mem.c src/bgc_rand.c src/bgc_regex.c
  src/bgc_sort.c src/bgc_string.c src/bgc_time.c src/regex.c
  src/files.c src/strings.c ../common/xctype.c src/dirs.c src/bgd_handles.c
  src/gfx/g_base.c src/gfx/g_bitmap.c src/gfx/g_clear.c src/gfx/g_grlib.c src/gfx/g_pal.c
  src/gfx/g_blendop.c src/gfx/g_conversion.c src/gfx/g_blit.c src/gfx/g_pixel.c
  src/gfx/libdraw.c src/gfx/libfont.c src/gfx/g_effects.c src/gfx/g_path.c
  ../common/b_crypt.c
  src/proc/instance.c src/proc/scheduler.c src/proc/proc_state.c src/proc/signals.c src/proc/timers.c
  src/program.c src/dcbr.c src/copy.c src/varspace_file.c src/modules.c
  src/misc.c src/frame_pace.c src/fmath.c src/native.c src/bgd_lowmem.c)
target_include_directories (bgdcore PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
# Drawing in software (src/gfx): bitmaps, pixel formats, palettes and blend
# tables (libgrbase.h), with the handles that modules give the scripts
# (bgd_handles.c, core/include/bgd_handles.h); blits and pixels (libblit.h,
# with g_blit_<platform>.c); primitives (libdraw.h) and fonts (libfont.h); the
# effects of mod_effects (g_effects.h) and the path finding of mod_path
# (g_path.h), whose modules keep the reading of their parameters.
# The modules that were their libraries keep only their exports
# (modules/libgrbase, modules/libblit, modules/libfont); libdraw had none.
target_include_directories (bgdcore PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include/gfx")

# The runtime's strings (strings.c, core/include/xstrings.h): the table of
# string slots with their usage counts that every module and bgdrtm use, and
# that reads the DCB's literals through the file layer, with the character
# tables of UCASE and LCASE (core/common/xctype.c, which bgdc also compiles).
#
# The file layer (files.c, core/include/files.h): its I/O backend for the
# platform (cmake/FilesNative.cmake), zlib for the compressed files, and the
# platform's C library shims it calls through (stat on Xbox, the newlib
# system calls on Zeebo). The shims are here, at the bottom, so that bgdrtm
# and the modules, which link bgdcore after them, find them too. bgdc
# compiles its own copy of files.c (core/bgdc/src/CMakeLists.txt).
include ("${CMAKE_SOURCE_DIR}/cmake/FilesNative.cmake")
bennugd_files_native (bgdcore)
target_link_libraries (bgdcore PRIVATE bennugd_headers)
target_link_libraries (bgdcore PUBLIC ZLIB::ZLIB)
# DES and triple DES (core/common/b_crypt.c, mod_crypt's engine; bgdc also
# compiles it), over libdes or OpenSSL.
if (USE_LIBDES)
  target_link_libraries (bgdcore PUBLIC des)
else ()
  target_link_libraries (bgdcore PUBLIC OpenSSL::Crypto)
endif ()
if (BENNUGD_PLATFORM_ZEEBO)
  target_sources (bgdcore PRIVATE
    "${CMAKE_SOURCE_DIR}/ports/zeebo/src/zeebo_dirent.c"
    "${CMAKE_SOURCE_DIR}/ports/zeebo/src/zeebo_posix.c"
    "${CMAKE_SOURCE_DIR}/ports/zeebo/src/zeebo_file.c"
    "${CMAKE_SOURCE_DIR}/ports/zeebo/src/zeebo_time.c"
  )
endif ()
if (BENNUGD_PLATFORM_XBOX)
  target_sources (bgdcore PRIVATE "${CMAKE_SOURCE_DIR}/ports/xbox/src/xbox_compat.c")
endif ()

# The processes (src/proc, include/bgc_proc.h): the instances with their
# memory and lists, the scheduler that runs one FRAME of every process, the
# hooks the modules give them and the model of the locals, which bgdrtm
# fills from the DCB; bgdrtm gives the scheduler the bytecode interpreter.
# The engines of mod_proc (signals.c) and mod_timers (timers.c), whose
# modules read the parameters and the clock.
#
# The program (src/program.c, include/bgc_program.h): its processes,
# globals, types and identifiers, read from the DCB (dcbr.c, from a file or
# from the memory of a native build), and what
# walks its types: the struct copy (copy.c) and SAVE and LOAD
# (varspace_file.c). The modules it imports (src/modules.c,
# include/bgc_modules.h): their variables resolved by name, their functions
# with the codes the program calls them by, their hooks and their start,
# from what bgdrtm finds of each (core/bgdrtm/src/sysprocs.c).
#
# The start and end of the runtime (misc.c: the arguments, OS_ID, the
# platform's own start in misc_<platform>.c, the modules' end), the frame
# pace (frame_pace.c, frame_pace_<platform>.c), fixed point and its sine
# tables (fmath.c) and the installing of processes translated to C
# (native.c).
# Their memory comes from bgd_lowmem.c (core/include/bgd_lowmem.h): low
# addresses where pointers must fit in 32 bits, with bgd_lowmem_<platform>.c
# on PS4 and PS5.
#
# The folders (dirs.c, core/include/dirs.h, mod_dir's engine): rmdir and the
# working folder for the platform (dirs_native.c, or dirs_<platform>.c in
# ports/<platform>/src, cmake/TargetPlatform.cmake), and glob(3) where the C
# library has none.
bennugd_platform_sources (bgdcore dirs g_blit bgd_lowmem misc frame_pace)
# fmath.c's tables use libm; the start of some platforms (misc_<platform>.c)
# and the web's frame pace call SDL.
if (UNIX OR (BENNUGD_CONSOLE AND NOT BENNUGD_PLATFORM_XBOX) OR BENNUGD_TARGET_PLATFORM MATCHES "^(ios|tvos)$")
  target_link_libraries (bgdcore PUBLIC m)
endif ()
if (BENNUGD_TARGET_PLATFORM MATCHES "^(ps2|ps3|ps4|vita|tvos|wasm)$")
  target_link_libraries (bgdcore PUBLIC ${BENNUGD_SDL3_TARGET})
endif ()
if (NOT BENNUGD_TARGET_PLATFORM MATCHES "^(wii|xbox360)$")
  target_sources (bgdcore PRIVATE src/dirs_native.c)
endif ()
if (BENNUGD_TARGET_PLATFORM MATCHES "^(switch|dreamcast|wii|ps2|vita|ps3|ps4|ps5|zeebo)$")
  target_sources (bgdcore PRIVATE src/nx_glob.c)
endif ()
if (BENNUGD_PLATFORM_XBOX360)
  target_sources (bgdcore PRIVATE "${CMAKE_SOURCE_DIR}/ports/xbox360/src/xbox360_glob.c")
endif ()
# bgd_platform.h (macros only). The bundled regex.h stays in src: it would hide
# the system one from whoever links bgdcore.
target_include_directories (bgdcore PRIVATE "${CMAKE_SOURCE_DIR}/core/include")
# The bundled GNU regex expects autoconf feature macros.
set_source_files_properties (src/regex.c PROPERTIES COMPILE_DEFINITIONS "STDC_HEADERS;HAVE_STRING_H")
# regex.c is an old copy of GNU regex, written in K&R C: clang warns on every
# function without a prototype. Those warnings, and only in this file.
set_property (SOURCE src/regex.c APPEND PROPERTY COMPILE_OPTIONS
  "$<$<C_COMPILER_ID:Clang,AppleClang>:-Wno-deprecated-non-prototype;-Wno-non-literal-null-conversion>")
# MSVC has no POSIX alloca in the link model used here; use malloc instead.
if (WIN32)
  set_property (SOURCE src/regex.c APPEND PROPERTY COMPILE_DEFINITIONS REGEX_MALLOC)
endif ()
if (NOT WIN32)
  target_link_libraries (bgdcore PUBLIC m)
endif ()
