/*
 *  Copyright © 2006-2013 SplinterGU (Fenix/Bennugd)
 *  Copyright © 2002-2006 Fenix Team (Fenix)
 *  Copyright © 1999-2002 José Luis Cebrián Pagüe (Fenix)
 *
 *  This file is part of Bennu - Game Development
 *
 *  This software is provided 'as-is', without any express or implied
 *  warranty. In no event will the authors be held liable for any damages
 *  arising from the use of this software.
 *
 *  Permission is granted to anyone to use this software for any purpose,
 *  including commercial applications, and to alter it and redistribute it
 *  freely, subject to the following restrictions:
 *
 *     1. The origin of this software must not be misrepresented; you must not
 *     claim that you wrote the original software. If you use this software
 *     in a product, an acknowledgment in the product documentation would be
 *     appreciated but is not required.
 *
 *     2. Altered source versions must be plainly marked as such, and must not be
 *     misrepresented as being the original software.
 *
 *     3. This notice may not be removed or altered from any source
 *     distribution.
 *
 */

/*
 * INCLUDES
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <sys/types.h>
#include <sys/stat.h>
#ifndef _WIN32
#include <unistd.h>
#else
#ifndef S_ISREG
#define S_ISREG(m) (((m) & _S_IFMT) == _S_IFREG)
#endif
#endif

#include "bgdi.h"
#include "bgdrtm.h"
#include "xstrings.h"
#include "dirs.h"
#include "bgd_platform.h"

#ifdef TARGET_ANDROID
#include "main_android.h"
#endif
#ifdef TARGET_SWITCH
#include "main_switch.h"
#endif
#ifdef TARGET_DC
#include "main_dc.h"
#endif
#ifdef TARGET_PSP
#include "main_psp.h"
#endif
#ifdef TARGET_VITA
#include "main_vita.h"
#endif
#ifdef TARGET_TVOS
#include "main_tvos.h"
#include <SDL3/SDL_main.h>
#endif
#ifdef TARGET_IOS
#include "main_ios.h"
#include <SDL3/SDL_main.h>
#endif
#ifdef TARGET_PS2
#include "main_ps2.h"
#endif
#ifdef TARGET_PS3
#include "main_ps3.h"
#endif
#ifdef TARGET_PS4
#include "main_ps4.h"
#include "ps4_log.h"
#endif
#ifdef TARGET_PS5
#include "main_ps5.h"
#include "ps5_log.h"
#endif
#ifdef TARGET_XBOX360
#include "main_xbox360.h"
#endif
#ifdef TARGET_XBOX
#include "main_xbox.h"
#include <hal/debug.h>
#endif
#include "debugger/mode.h"
#ifdef BGD_IDE_DEBUGGER
int bgdi_debugging;
#ifdef BGD_DEBUG_LISTEN
#include "debugger/listen.h"
#endif
#endif
#ifdef BGD_EMBEDDED_PLAYER
int bgdi_embedded;
#endif
#ifdef TARGET_PANDORA
#include "main_pandora.h"
#endif
#ifdef TARGET_ZEEBO
#include "main_zeebo.h"
#endif
#ifdef TARGET_WII
#include "main_wii.h"
#endif
#ifdef TARGET_WIN32
#include "main_win32.h"
#endif

#ifdef BGD_NATIVE
/* Written by bgdc --native with the program (doc/native.md). */
extern void bgd_native_install( void );
extern const unsigned char bgd_native_dcb[];
extern const int bgd_native_dcb_size;
#endif
#ifdef TARGET_LIBRETRO
#define SDL_MAIN_HANDLED
#endif

/* ---------------------------------------------------------------------- */

static char * dcb_exts[] = { ".dcb", ".dat", ".bin", NULL };

static int standalone  = 0;  /* 1 only if this is an standalone interpreter   */
static int embedded    = 0;  /* 1 only if this is a stub with an embedded DCB */
static const char * listen_address = NULL; /* --listen: debugger over TCP */
static int listen_wait = 1; /* --listen-nowait starts the game detached */

/* ---------------------------------------------------------------------- */

/*
 *  FUNCTION : main
 *
 *  Main function
 *
 *  PARAMS:
 *      INT n: ERROR LEVEL to return to OS
 *
 *  RETURN VALUE:
 *      No value
 *
 */

#ifdef TARGET_LIBRETRO
int bgdi_main( int argc, char *argv[] )
#else
int main( int argc, char *argv[] )
#endif
{
    char * filename = NULL, dcbname[ __MAX_PATH ], *ptr, *arg0, *ext ;
    int i, j, ret = -1;
    file * fp = NULL;
    INSTANCE * mainproc_running;
    dcb_signature dcb_signature;

    /* disable stdout buffering */
#if !defined(TARGET_PS2) && !defined(TARGET_PS4) && !defined(TARGET_PS5) && !defined(TARGET_XBOX) && !defined(TARGET_XBOX360)
    setvbuf( stdout, NULL, _IONBF, BUFSIZ );
#endif

#ifdef TARGET_ANDROID
    {
        char * android_dcb = bgdi_android_startup( argc, argv, &standalone );
        if ( android_dcb )
            filename = android_dcb;
    }
#endif

#ifdef TARGET_SWITCH
    {
        char * switch_dcb = bgdi_switch_startup( argc, argv, &standalone );
        if ( switch_dcb )
            filename = switch_dcb;
    }
#endif

#ifdef TARGET_DC
    {
        char * dc_dcb = bgdi_dc_startup( argc, argv, &standalone );
        if ( dc_dcb )
            filename = dc_dcb;
    }
#endif

#ifdef TARGET_PSP
    {
        char * psp_dcb = bgdi_psp_startup( argc, argv, &standalone );
        if ( psp_dcb )
            filename = psp_dcb;
    }
#endif

#ifdef TARGET_VITA
    {
        static char * vita_argv[2] = { "app0:/eboot.bin", NULL };
        char * vita_dcb;

        if ( argc < 1 || !argv || !argv[0] )
        {
            argc = 1;
            argv = vita_argv;
        }

        vita_dcb = bgdi_vita_startup( argc, argv, &standalone );
        if ( vita_dcb )
            filename = vita_dcb;
    }
#endif

#ifdef TARGET_TVOS
    {
        static char * tvos_argv[2] = { "bgdi", NULL };
        char * tvos_dcb;

        if ( argc < 1 || !argv || !argv[0] )
        {
            argc = 1;
            argv = tvos_argv;
        }

        tvos_dcb = bgdi_tvos_startup( argc, argv, &standalone );
        if ( tvos_dcb )
            filename = tvos_dcb;
    }
#endif

#ifdef TARGET_IOS
    {
        static char * ios_argv[2] = { "bgdi", NULL };
        char * ios_dcb;

        if ( argc < 1 || !argv || !argv[0] )
        {
            argc = 1;
            argv = ios_argv;
        }

        ios_dcb = bgdi_ios_startup( argc, argv, &standalone );
        if ( ios_dcb )
            filename = ios_dcb;
    }
#endif

#ifdef TARGET_PS2
    {
        static char * ps2_argv[2] = { "bgdi", NULL };
        char * ps2_dcb;

        if ( argc < 1 || !argv || !argv[0] )
        {
            argc = 1;
            argv = ps2_argv;
        }

        ps2_dcb = bgdi_ps2_startup( argc, argv, &standalone );
        if ( ps2_dcb )
            filename = ps2_dcb;
        if ( filename && argv && argv[0] )
            bgdi_ps2_use_device_argv0( filename, argv );
    }
#endif

#ifdef TARGET_PS3
    {
        static char * ps3_argv[2] = { "EBOOT.BIN", NULL };
        char * ps3_dcb;

        if ( argc < 1 || !argv || !argv[0] )
        {
            argc = 1;
            argv = ps3_argv;
        }

        ps3_dcb = bgdi_ps3_startup( argc, argv, &standalone );
        if ( ps3_dcb )
            filename = ps3_dcb;
    }
#endif

#ifdef TARGET_PS4
    {
        static char * ps4_argv[2] = { "eboot.bin", NULL };
        char * ps4_dcb;

        if ( argc < 1 || !argv || !argv[0] )
        {
            argc = 1;
            argv = ps4_argv;
        }

        ps4_dcb = bgdi_ps4_startup( argc, argv, &standalone );
        if ( ps4_dcb )
            filename = ps4_dcb;
        ps4_log_write( "bgdi: PS4 startup returned" );
    }
#endif

#ifdef TARGET_PS5
    {
        static char * ps5_argv[2] = { "bgdi.elf", NULL };
        char * ps5_dcb;

        if ( argc < 1 || !argv || !argv[0] )
        {
            argc = 1;
            argv = ps5_argv;
        }

        ps5_dcb = bgdi_ps5_startup( argc, argv, &standalone );
        if ( ps5_dcb )
            filename = ps5_dcb;
        ps5_log_write( "bgdi: PS5 startup returned" );
    }
#endif

#ifdef TARGET_XBOX360
    {
        static char * xbox360_argv[2] = { "xenon.elf", NULL };
        char * xbox360_dcb;

        if ( argc < 1 || !argv || !argv[0] )
        {
            argc = 1;
            argv = xbox360_argv;
        }

        xbox360_dcb = bgdi_xbox360_startup( argc, argv, &standalone );
        if ( xbox360_dcb )
            filename = xbox360_dcb;
    }
#endif

#ifdef TARGET_XBOX
    {
        static char * xbox_argv[2] = { "default.xbe", NULL };
        char * xbox_dcb;

        if ( argc < 1 || !argv || !argv[0] )
        {
            argc = 1;
            argv = xbox_argv;
        }

        xbox_dcb = bgdi_xbox_startup( argc, argv, &standalone );
        if ( xbox_dcb )
            filename = xbox_dcb;
    }
#endif

#ifdef TARGET_PANDORA
    {
        char * pandora_dcb = bgdi_pandora_startup( argc, argv, &standalone );
        if ( pandora_dcb )
            filename = pandora_dcb;
    }
#endif

#ifdef TARGET_ZEEBO
    {
        static char * zeebo_argv[2] = { "bgdi.elf", NULL };
        char * zeebo_dcb;

        if ( argc < 1 || !argv || !argv[0] )
        {
            argc = 1;
            argv = zeebo_argv;
        }

        zeebo_dcb = bgdi_zeebo_startup( argc, argv, &standalone );
        if ( zeebo_dcb )
            filename = zeebo_dcb;
    }
#endif

#ifdef TARGET_WII
    {
        /* Dolphin File→Open and HBC pass argc=0 / argv=NULL. main() later does
         * argv[0] = filename, which is a write to 0x00000000. */
        static char * wii_argv[2] = { "bgdi", NULL };
        char * wii_dcb;

        if ( argc < 1 || !argv || !argv[0] )
        {
            argc = 1;
            argv = wii_argv;
        }

        wii_dcb = bgdi_wii_startup( argc, argv, &standalone );
        if ( wii_dcb )
            filename = wii_dcb;
    }
#endif

    /* get my executable name */

#ifdef TARGET_WIN32
    arg0 = bgdi_win32_resolve_argv0( argc, argv );
#elif defined(BENNUGD_PS5_NATIVE_TITLE)
    arg0 = strdup( "/app0/eboot.bin" );
#else
    if ( argc < 1 || !argv || !argv[0] )
        arg0 = strdup( "bgdi" );
    else
        arg0 = strdup( argv[0] );
#endif

    ptr = arg0 + strlen( arg0 );
    while ( ptr > arg0 && ptr[-1] != '\\' && ptr[-1] != '/' ) ptr-- ;

    appexename = strdup( ptr );

    /* get executable full pathname  */
    fp = NULL;
    appexefullpath = getfullpath( arg0 );
    if ( ( !strchr( arg0, '\\' ) && !strchr( arg0, '/' ) ) )
    {
        struct stat st;
        if ( stat( appexefullpath, &st ) || !S_ISREG( st.st_mode ) )
        {
            char *p = whereis( appexename );
            if ( p )
            {
                char * tmp = calloc( 1, strlen( p ) + strlen( appexename ) + 2 );
                free( appexefullpath );
                sprintf( tmp, "%s/%s", p, appexename );
                appexefullpath = getfullpath( tmp );
                free( tmp );
            }
        }
    }

    /* get pathname of executable */
    free(arg0);
    if ( !appexefullpath ) appexefullpath = strdup( "" );
    ptr = ( appexename && appexefullpath ) ? strstr( appexefullpath, appexename ) : NULL;
    if ( !ptr ) ptr = appexefullpath + strlen( appexefullpath );
    appexepath = calloc( 1, (size_t)( ptr - appexefullpath ) + 1 );
    strncpy( appexepath, appexefullpath, ptr - appexefullpath );

#if defined(BGD_NATIVE)
    standalone = 0 ;   /* the game is the executable, whatever its name */
#elif defined(BGD_STANDALONE_INTERPRETER) || defined(BENNUGD_PS5_NATIVE_TITLE)
    standalone = 1 ;
#else
    standalone = ( strncmpi( appexename, "bgdi", 4 ) == 0 ) ;
#endif

    /* add binary path */
    file_addp( appexepath );

#ifdef BGD_NATIVE
    /* Native build: the DCB is in the program (bgd_native_dcb), not at EOF.
       A port's startup may have named a DCB: it only names the program. */
    if ( !filename ) filename = appexefullpath;
#else
    if ( !standalone )
    {
        /* Hand-made interpreter: search for DCB at EOF */
        fp = file_open( appexefullpath, "rb0" );
        if ( fp )
        {
            file_seek( fp, -( int )sizeof( dcb_signature ), SEEK_END );
            file_read( fp, &dcb_signature, sizeof( dcb_signature ) );

            if ( strcmp( dcb_signature.magic, DCB_STUB_MAGIC ) == 0 )
            {
                ARRANGE_DWORD( &dcb_signature.dcb_offset );
                embedded = 1;
            }
        }

        filename = appexefullpath;
    }
#endif

    if ( standalone )
    {
        /* Calling BGDI.EXE so we must get all command line params */

        for ( i = 1 ; i < argc ; i++ )
        {
            // Consume interpreter switches only before the DCB. Do not pass
            // them to the game or interpret them as clusters of short options.
            if ( !filename && ( !strcmp(argv[i], "-v") || !strcmp(argv[i], "--version") ) )
            {
                printf( BGDI_VERSION "\n" );
                return 0;
            }
            if ( !filename && ( !strcmp(argv[i], "--listen") || !strcmp(argv[i], "--listen-nowait") ) )
            {
#ifdef BGD_DEBUG_LISTEN
                if ( i == argc - 1 )
                {
                    fprintf(stderr, "--listen needs an address: [host:]port\n");
                    return 1;
                }
                listen_address = argv[i+1];
                listen_wait = !strcmp(argv[i], "--listen");
                memmove(&argv[i], &argv[i+2], sizeof(char *) * (argc - i - 1));
                argc -= 2;
                i--;
                continue;
#elif defined(BGD_IDE_DEBUGGER)
                fprintf(stderr, "--listen is not available on this platform\n");
                return 1;
#else
                fprintf(stderr, "--listen needs bgdi-debug (desktop builds)\n");
                return 1;
#endif
            }
            if ( !strcmp(argv[i], "--debug") || !strcmp(argv[i], "--embedded") )
            {
                if ( filename ) continue;
                if ( !strcmp(argv[i], "--debug") )
                {
#ifdef BGD_IDE_DEBUGGER
                    bgdi_debugging = 1;
#else
                    fprintf(stderr, "--debug needs bgdi-debug (desktop and web builds)\n");
                    return 1;
#endif
                }
                else
                {
#ifdef BGD_EMBEDDED_PLAYER
                    const char *path = getenv("FPG_PLAYER_FILE");
                    if ( !path || !*path )
                    {
                        fprintf(stderr, "--embedded requires FPG_PLAYER_FILE\n");
                        return 1;
                    }
                    if (!bgdi_attach_player()) {
                        fprintf(stderr, "Cannot map the --embedded player buffer\n");
                        return 1;
                    }
                    bgdi_embedded = 1;
#else
                    fprintf(stderr, "--embedded needs bgdi-debug (desktop builds)\n");
                    return 1;
#endif
                }
                memmove(&argv[i], &argv[i+1], sizeof(char *) * (argc - i));
                argc--;
                i--;
                continue;
            }
            if ( argv[i][0] == '-' )
            {
                j = 1 ;
                while ( argv[i][j] )
                {
                    if ( argv[i][j] == 'd' ) debug++;
                    if ( argv[i][j] == 'i' )
                    {
                        if ( argv[i][j+1] == 0 )
                        {
                            if ( i == argc - 1 )
                            {
                                fprintf( stderr, "You must provide a directory" ) ;
                                exit( 0 );
                            }
                            file_addp( argv[i+1] );
                            i++ ;
                            break ;
                        }
                        file_addp( &argv[i][j + 1] ) ;
                        break ;
                    }
                    j++ ;
                }
            }
            else
            {
                if ( !filename )
                {
                    filename = argv[i] ;
                    if ( i < argc - 1 ) memmove( &argv[i], &argv[i+1], sizeof( char* ) * ( argc - i - 1 ) ) ;
                    argc-- ;
                    i-- ;
                }
            }
        }

        if ( !filename )
        {
            printf( BGDI_VERSION "\n"
                    "Bennu Game Development Interpreter\n"
                    "\n"
                    "Copyright (c) 2006-2013 SplinterGU (Fenix/BennuGD)\n"
                    "Copyright (c) 2002-2006 Fenix Team (Fenix)\n"
                    "Copyright (c) 1999-2002 José Luis Cebrián Pagüe (Fenix)\n"
                    "\n"
                    "Usage: %s [options] <data code block file>[.dcb]\n"
                    "\n"
#ifdef BGD_IDE_DEBUGGER
                    "   --debug     Enable the IDE debugger protocol (compile with bgdc -g)\n"
#endif
#ifdef BGD_DEBUG_LISTEN
                    "   --listen [host:]port  With --debug, wait for bgdi-dap to attach over TCP\n"
                    "   --listen-nowait [host:]port  The same, but start the game at once\n"
#endif
#ifdef BGD_EMBEDDED_PLAYER
                    "   --embedded  Use shared video and input via FPG_PLAYER_FILE\n"
#endif
#if defined(BGD_EMBEDDED_PLAYER) && defined(BGD_IDE_DEBUGGER)
                    "   IDE mode: bgdi-debug --embedded --debug game.dcb\n"
#endif
                    "   -d       Activate DEBUG mode (several -d for increment debug level)\n"
                    "   -i dir   Adds the directory to the PATH\n"
                    "   -v       Show the version and exit (also --version)\n"
                    "\n"
                    "This software is provided 'as-is', without any express or implied\n"
                    "warranty. In no event will the authors be held liable for any damages\n"
                    "arising from the use of this software.\n"
                    "\n"
                    "Permission is granted to anyone to use this software for any purpose,\n"
                    "including commercial applications, and to alter it and redistribute it\n"
                    "freely, subject to the following restrictions:\n"
                    "\n"
                    "   1. The origin of this software must not be misrepresented; you must not\n"
                    "   claim that you wrote the original software. If you use this software\n"
                    "   in a product, an acknowledgment in the product documentation would be\n"
                    "   appreciated but is not required.\n"
                    "\n"
                    "   2. Altered source versions must be plainly marked as such, and must not be\n"
                    "   misrepresented as being the original software.\n"
                    "\n"
                    "   3. This notice may not be removed or altered from any source\n"
                    "   distribution.\n"
                    , appexename ) ;
            return -1 ;
        }
    }

    /* Initialization (modules needed before dcb_load) */

    string_init() ;
    init_c_type() ;

    /* Init application title for windowed modes */

    strcpy( dcbname, filename ) ;

    ptr = filename + strlen( filename );
    while ( ptr > filename && ptr[-1] != '\\' && ptr[-1] != '/' ) ptr-- ;

    appname = strdup( ptr ) ;
    if ( strlen( appname ) > 3 )
    {
        char ** dcbext = dcb_exts, *ext = &appname[ strlen( appname ) - 4 ];
#ifdef TARGET_WIN32
        if ( !bgdi_win32_strip_exe_suffix( ext ) )
#endif
        while ( dcbext && *dcbext )
        {
            if ( !strncmpi( ext, *dcbext, 4 ) )
            {
                *ext = '\0';
                break;
            }
            dcbext++;
        }
    }

#ifdef __DEBUG__
printf( "appname        %s\n", appname);
printf( "appexename     %s\n", appexename);
printf( "appexepath     %s\n", appexepath);
printf( "appexefullpath %s\n", appexefullpath);
printf( "dcbname        %s\n", dcbname);
fflush(stdout);
#endif

#ifdef BGD_NATIVE
    if ( !dcb_load_mem( bgd_native_dcb, bgd_native_dcb_size, dcbname ) )
    {
        fprintf( stderr, "%s: the embedded DCB isn't version %d DCB compatible\n", appname, DCB_VERSION >> 8 ) ;
        return -1 ;
    }
#else
    if ( !embedded )
    {
        /* First try to load directly (we expect myfile.dcb) */
#ifdef TARGET_PS4
        ps4_log_write( "bgdi: loading DCB" );
#endif
#ifdef TARGET_PS5
        ps5_log_write( "bgdi: loading DCB" );
#endif
        if ( !dcb_load( dcbname ) )
        {
            char ** dcbext = dcb_exts;
            int dcbloaded = 0;

            while ( dcbext && *dcbext )
            {
#ifdef TARGET_XBOX
                /* Xbox has no relative paths; keep drive+dir from the discovered file. */
                {
                    size_t prefix = ( size_t )( ptr - filename );
                    if ( prefix && prefix < sizeof( dcbname ) )
                    {
                        memcpy( dcbname, filename, prefix );
                        dcbname[prefix] = '\0';
                        strncat( dcbname, appname, sizeof( dcbname ) - strlen( dcbname ) - 1 );
                        strncat( dcbname, *dcbext, sizeof( dcbname ) - strlen( dcbname ) - 1 );
                    }
                    else
                    {
                        snprintf( dcbname, sizeof( dcbname ), "%s%s", appname, *dcbext );
                    }
                }
#else
                strcpy( dcbname, appname ) ;
                strcat( dcbname, *dcbext ) ;
#endif
                if (( dcbloaded = dcb_load( dcbname ) ) ) break;
                dcbext++;
            }

            if ( !dcbloaded )
            {
#ifdef TARGET_PS4
                ps4_log_write( "bgdi: DCB load failed" );
#endif
#ifdef TARGET_PS5
                ps5_log_write( "bgdi: DCB load failed" );
#endif
#ifdef TARGET_XBOX
                {
                    char msg[256];
                    snprintf( msg, sizeof( msg ), "DCB load failed:\n%s", filename );
                    bgdi_xbox_hang( msg );
                }
#endif
                printf( "%s: doesn't exist or isn't version %d DCB compatible\n", filename, DCB_VERSION >> 8 ) ;
                return -1 ;
            }
        }
#ifdef TARGET_PS4
        ps4_log_write( "bgdi: DCB loaded" );
#endif
#ifdef TARGET_PS5
        ps5_log_write( "bgdi: DCB loaded" );
#endif
#ifdef TARGET_XBOX
        debugPrint( "DCB loaded\n" );
#endif
    }
    else
    {
        dcb_load_from( fp, dcbname, dcb_signature.dcb_offset );
    }
#endif

#ifdef BGD_NATIVE
    /* Native build: the processes translated to C replace their bytecode. */
    bgd_native_install();
#endif

    /* If the dcb is not in debug mode */

#ifdef BGD_IDE_DEBUGGER
    if ( bgdi_debugging && !dcb.data.NSourceFiles )
    {
        fprintf(stderr, "--debug requires a DCB compiled with bgdc -g\n");
        return 1;
    }
    /* The running VM polls the stdin pipe for pause requests. A buffered stdin
       could read a pause together with the previous command and hide it there. */
    if ( bgdi_debugging ) setvbuf( stdin, NULL, _IONBF, 0 );
#endif
    if ( listen_address )
    {
#ifdef BGD_DEBUG_LISTEN
        if ( !bgdi_debugging )
        {
            fprintf(stderr, "--listen requires --debug\n");
            return 1;
        }
        /* Wait before the modules open a window, so a failed attach leaves nothing behind. */
        if ( !editor_listen( listen_address, listen_wait ) ) return 1;
#endif
    }
    if ( dcb.data.NSourceFiles == 0 ) debug = 0;

    /* Initialization (modules needed after dcb_load) */

#ifdef TARGET_PS4
    ps4_log_write( "bgdi: initializing modules" );
#endif
#ifdef TARGET_PS5
    ps5_log_write( "bgdi: initializing modules" );
#endif
    sysproc_init() ;
#ifdef TARGET_PS4
    ps4_log_write( "bgdi: modules initialized" );
#endif
#ifdef TARGET_PS5
    ps5_log_write( "bgdi: modules initialized" );
#endif
#ifdef TARGET_XBOX
    debugPrint( "modules ok\n" );
#endif

#ifdef TARGET_WIN32
    bgdi_win32_hide_own_console();
#endif

    if ( argv && argc > 0 )
        argv[0] = filename;
#ifdef TARGET_PS4
    ps4_log_write( "bgdi: entering runtime" );
#endif
#ifdef TARGET_PS5
    ps5_log_write( "bgdi: entering runtime" );
#endif
#ifndef BGD_STANDALONE
    interpreter_install() ;     /* a standalone game has no interpreter */
#endif
    bgdrtm_entry( argc, argv );

    if ( mainproc )
    {
        mainproc_running = instance_new( mainproc, NULL ) ;
#ifdef TARGET_PS4
        ps4_log_write( "bgdi: starting scheduler" );
#endif
#ifdef TARGET_PS5
        ps5_log_write( "bgdi: starting scheduler" );
#endif
#ifdef TARGET_XBOX
        debugPrint( "starting game\n" );
#endif
        ret = instance_go_all() ;
    }
#ifdef TARGET_XBOX
    else
    {
        bgdi_xbox_hang( "no main process in DCB" );
    }
#endif

    bgdrtm_exit( ret );
#ifdef TARGET_XBOX
    {
        char msg[64];
        snprintf( msg, sizeof( msg ), "exit code %d", ret );
        bgdi_xbox_hang( msg );
    }
#endif

    free( appexename        );
    free( appexepath        );
    free( appexefullpath    );
    free( appname           );

    return ret;
}

