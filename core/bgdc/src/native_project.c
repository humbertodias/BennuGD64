/*
 * bgdc --project <dir>: a C project of the program (doc/native.md, "A C project").
 *
 * main.c writes the C (native_c.c) to <dir>/src/<name>.c and the DCB to
 * <dir>/<name>.dcb; this writes what builds that C with a BennuGD64 checkout:
 *
 *   CMakeLists.txt   cmake -S <dir> -B <dir>/build && cmake --build <dir>/build
 *                    builds the game with this machine's toolchain
 *   build.cmake      cmake -P <dir>/build.cmake <preset|port> [options] builds
 *                    it for any port, through the checkout's scripts/native.cmake
 *   README.md        how, and what the checkout must be
 *
 * The C is built with the runtime of the checkout, not with an installed one:
 * the checkout is the one this bgdc was built from (BGDC_SOURCE_DIR), unless
 * --bennugd gives another, and the project's cache can change it.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#endif

#include "bgdc.h"

#ifndef BGDC_SOURCE_DIR
#define BGDC_SOURCE_DIR ""
#endif

/* Makes path and the folders above it; 0 on failure. */
int native_project_mkdir( const char * path )
{
    char buffer[__MAX_PATH] ;
    size_t n, length = strlen( path ) ;

    if ( !length || length >= sizeof( buffer ) ) return 0 ;
    memcpy( buffer, path, length + 1 ) ;
    for ( n = 1 ; n <= length ; n++ )
    {
        if ( buffer[n] != '/' && buffer[n] != '\\' && buffer[n] != '\0' ) continue ;
        buffer[n] = '\0' ;
#ifdef _WIN32
        if ( _mkdir( buffer ) != 0 && errno != EEXIST && !( n == 2 && buffer[1] == ':' ) ) return 0 ;
#else
        if ( mkdir( buffer, 0777 ) != 0 && errno != EEXIST ) return 0 ;
#endif
        buffer[n] = path[n] ;
    }
    return 1 ;
}

/* Writes s as the inside of a CMake quoted argument: '/' for '\', and \" \$ \\ escaped. */
static void cmake_quoted( FILE * f, const char * s )
{
    for ( ; *s ; s++ )
    {
        if ( *s == '\\' ) fputc( '/', f ) ;
        else if ( *s == '"' || *s == '$' || *s == ';' ) { fputc( '\\', f ) ; fputc( *s, f ) ; }
        else fputc( *s, f ) ;
    }
}

static FILE * open_in( const char * dir, const char * name )
{
    char path[__MAX_PATH] ;
    FILE * f ;

    snprintf( path, sizeof( path ), "%s/%s", dir, name ) ;
    f = fopen( path, "w" ) ;
    if ( !f ) fprintf( stdout, "ERROR: can't open %s\n", path ) ;
    return f ;
}

static int write_cmakelists( const char * dir, const char * name, const char * source, const char * checkout, int standalone )
{
    FILE * f = open_in( dir, "CMakeLists.txt" ) ;
    if ( !f ) return 0 ;

    fprintf( f, "# Written by bgdc --project from %s (BennuGD64 %s).\n", source, BENNUGD_VERSION ) ;
    fprintf( f,
        "# Builds the game with a BennuGD64 checkout (its doc/native.md, \"A C project\"):\n"
        "#   cmake -S . -B build && cmake --build build     with this machine's toolchain\n"
        "#   cmake -P build.cmake <preset|port> [options]   for any port (see build.cmake)\n"
        "# src/%s.c holds the program's processes as C and its DCB: edit it, or write\n"
        "# it again with the checkout's bgdc (bgdc --project . <program>).\n\n", name ) ;
    fprintf( f, "cmake_minimum_required (VERSION 3.19)\nproject (%s NONE)\n\n", name ) ;
    fprintf( f, "set (BENNUGD64_SOURCE \"" ) ;
    cmake_quoted( f, checkout ) ;
    fprintf( f, "\" CACHE PATH \"The BennuGD64 checkout that builds the game\")\n" ) ;
    fprintf( f,
        "set (BENNUGD64_PRESET \"static\" CACHE STRING \"Its preset or port (cmake --list-presets in the checkout)\")\n"
        "set (BENNUGD64_LOCAL ON CACHE BOOL \"Build with this machine's toolchain; OFF builds in the port's Docker image\")\n"
        "set (GAME_TITLE \"\" CACHE STRING \"The title the package shows; empty is the program's name\")\n"
        "set (GAME_NAME \"\" CACHE STRING \"The package's file name; empty is the program's name in lower case\")\n"
        "set (GAME_ID \"\" CACHE STRING \"Five digits for the title IDs; empty is made from the name\")\n" ) ;
    fprintf( f, "option (GAME_STANDALONE \"Build without the interpreter (static presets; every instruction is C)\" %s)\n\n",
             standalone ? "ON" : "OFF" ) ;
    fprintf( f,
        "if (NOT EXISTS \"${BENNUGD64_SOURCE}/scripts/native.cmake\")\n"
        "  message (FATAL_ERROR \"BENNUGD64_SOURCE (${BENNUGD64_SOURCE}) is not a BennuGD64 checkout: \"\n"
        "    \"give one with -DBENNUGD64_SOURCE=<dir>\")\n"
        "endif ()\n"
        "set (_args)\n"
        "if (BENNUGD64_LOCAL)\n  list (APPEND _args --local)\nendif ()\n"
        "if (GAME_STANDALONE)\n  list (APPEND _args --standalone)\nendif ()\n"
        "foreach (_option IN ITEMS TITLE NAME ID)\n"
        "  if (NOT GAME_${_option} STREQUAL \"\")\n"
        "    string (TOLOWER \"${_option}\" _flag)\n"
        "    list (APPEND _args \"--${_flag}\" \"${GAME_${_option}}\")\n"
        "  endif ()\n"
        "endforeach ()\n"
        "add_custom_target (game ALL\n"
        "  COMMAND \"${CMAKE_COMMAND}\" -P \"${BENNUGD64_SOURCE}/scripts/native.cmake\" \"${BENNUGD64_PRESET}\"\n"
        "    \"${CMAKE_CURRENT_SOURCE_DIR}/src/%s.c\" ${_args} --out \"${CMAKE_CURRENT_BINARY_DIR}/game\"\n"
        "  DEPENDS \"${CMAKE_CURRENT_SOURCE_DIR}/src/%s.c\"\n"
        "  COMMENT \"BennuGD64 ${BENNUGD64_PRESET}: %s\"\n"
        "  VERBATIM USES_TERMINAL\n"
        ")\n", name, name, name ) ;
    fclose( f ) ;
    return 1 ;
}

static int write_build_script( const char * dir, const char * name, const char * checkout, int standalone )
{
    FILE * f = open_in( dir, "build.cmake" ) ;
    if ( !f ) return 0 ;

    fprintf( f,
        "# Builds this project's game for a BennuGD64 preset or port:\n"
        "#   cmake -P build.cmake <preset|port> [--local] [--standalone] [--title <t>] [--name <n>] [--id <digits>] [--icon <png>]\n"
        "# The options are scripts/native.cmake's (its doc/native.md); the package goes to\n"
        "# out/<preset> unless --out is given. BENNUGD64_SOURCE in the environment names\n"
        "# another checkout than the one recorded here.\n\n"
        "cmake_minimum_required (VERSION 3.19)\n" ) ;
    fprintf( f, "set (_checkout \"" ) ;
    cmake_quoted( f, checkout ) ;
    fprintf( f, "\")\n" ) ;
    fprintf( f,
        "if (NOT \"$ENV{BENNUGD64_SOURCE}\" STREQUAL \"\")\n  set (_checkout \"$ENV{BENNUGD64_SOURCE}\")\nendif ()\n"
        "if (NOT EXISTS \"${_checkout}/scripts/native.cmake\")\n"
        "  message (FATAL_ERROR \"${_checkout} is not a BennuGD64 checkout: set BENNUGD64_SOURCE\")\n"
        "endif ()\n"
        "# The arguments after the script's name.\n"
        "set (_first 0)\n"
        "while (_first LESS CMAKE_ARGC AND NOT CMAKE_ARGV${_first} STREQUAL \"-P\")\n"
        "  math (EXPR _first \"${_first} + 1\")\n"
        "endwhile ()\n"
        "math (EXPR _index \"${_first} + 2\")\n"
        "set (_args)\n"
        "set (_out \"\")\n"
        "while (_index LESS CMAKE_ARGC)\n"
        "  list (APPEND _args \"${CMAKE_ARGV${_index}}\")\n"
        "  if (\"${CMAKE_ARGV${_index}}\" STREQUAL \"--out\")\n    set (_out given)\n  endif ()\n"
        "  math (EXPR _index \"${_index} + 1\")\n"
        "endwhile ()\n"
        "list (LENGTH _args _count)\n"
        "if (_count EQUAL 0)\n"
        "  message (FATAL_ERROR \"usage: cmake -P build.cmake <preset|port> [scripts/native.cmake options]\")\n"
        "endif ()\n"
        "list (GET _args 0 _preset)\n"
        "list (REMOVE_AT _args 0)\n"
        "if (_out STREQUAL \"\")\n"
        "  list (APPEND _args --out \"${CMAKE_CURRENT_LIST_DIR}/out/${_preset}\")\n"
        "endif ()\n" ) ;
    /* Written with --standalone: the game always builds without the interpreter. */
    if ( standalone )
        fprintf( f,
            "# Written by bgdc --project --standalone: without the interpreter.\n"
            "if (NOT \"--standalone\" IN_LIST _args)\n  list (APPEND _args --standalone)\nendif ()\n" ) ;
    fprintf( f,
        "execute_process (COMMAND \"${CMAKE_COMMAND}\" -P \"${_checkout}/scripts/native.cmake\" \"${_preset}\"\n"
        "    \"${CMAKE_CURRENT_LIST_DIR}/src/%s.c\" ${_args}\n"
        "  RESULT_VARIABLE _result)\n"
        "if (NOT _result EQUAL 0)\n  message (FATAL_ERROR \"The build for ${_preset} failed (${_result})\")\nendif ()\n", name ) ;
    fclose( f ) ;
    return 1 ;
}

static int write_readme( const char * dir, const char * name, const char * source, const char * checkout, int standalone )
{
    FILE * f = open_in( dir, "README.md" ) ;
    if ( !f ) return 0 ;

    fprintf( f, "# %s\n\n", name ) ;
    fprintf( f,
        "A BennuGD64 game as a C project, written by `bgdc --project` from `%s`\n"
        "(BennuGD64 %s). `src/%s.c` holds its processes as C and its DCB; `%s.dcb` is\n"
        "the same DCB, for `bgdi` or `bgdi-debug`.\n\n", source, BENNUGD_VERSION, name, name ) ;
    fprintf( f,
        "The game builds with the runtime of a BennuGD64 checkout, by default `%s`.\n"
        "It must be the version that wrote the C: a C written by another one stops\n"
        "the build (`VMN_FORMAT`), and processes whose code differs from the DCB run\n"
        "interpreted. To move to another version, write the project again with its\n"
        "`bgdc --project`.\n\n", checkout ) ;
    if ( standalone )
        fprintf( f,
            "It was written with `--standalone`: the game builds without the interpreter\n"
            "(static presets only), with only the modules it imports.\n\n" ) ;
    else
        fprintf( f,
            "`-DGAME_STANDALONE=ON`, or `--standalone` for `build.cmake`, builds it\n"
            "without the interpreter (static presets), with only the modules it imports.\n\n" ) ;
    fprintf( f,
        "This machine's game (the `static` preset by default):\n\n"
        "```shell\n"
        "cmake -S . -B build && cmake --build build     # build/game/\n"
        "cmake -S . -B build -DBENNUGD64_SOURCE=/path/to/BennuGD64 -DGAME_TITLE=\"My Game\"\n"
        "```\n\n"
        "Any port, in the port's Docker image or with `--local`:\n\n"
        "```shell\n"
        "cmake -P build.cmake psp --title \"My Game\"      # out/psp/\n"
        "BENNUGD64_SOURCE=/path/to/BennuGD64 cmake -P build.cmake switch\n"
        "```\n" ) ;
    fclose( f ) ;
    return 1 ;
}

int native_project_write( const char * dir, const char * name, const char * source, const char * checkout, int standalone )
{
    FILE * f ;

    if ( !checkout || !*checkout ) checkout = BGDC_SOURCE_DIR ;
    if ( !write_cmakelists( dir, name, source, checkout, standalone ) ) return 0 ;
    if ( !write_build_script( dir, name, checkout, standalone ) ) return 0 ;
    if ( !write_readme( dir, name, source, checkout, standalone ) ) return 0 ;
    f = open_in( dir, ".gitignore" ) ;
    if ( !f ) return 0 ;
    fprintf( f, "/build/\n/out/\n" ) ;
    fclose( f ) ;
    return 1 ;
}
