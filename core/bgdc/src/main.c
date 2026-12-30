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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <time.h>

#ifdef _WIN32
/* NEEDED FOR LOCALE DETECTION */
#include <windows.h>
#include <windef.h>
#include <winnls.h>
#include "shlwapi.h"
#include <direct.h>
#endif

#include "bgdc.h"

#include "errors.h"

/* --------------------------------------------------------------------------- */

#define REMOVE_EXT(s) {char *p; if ((p = strrchr(s, '.')) && (p > strrchr(s, '\\') && p > strrchr(s, '/'))) * p = '\0';}

extern int load_file( char * filename );
extern void import_files( char * filename );
extern void add_simple_define( char * macro, char *text );
extern int dcb_options;

extern int dcb_load_lib( const char * filename );

/* --------------------------------------------------------------------------- */

char langinfo[64];

extern int debug;
int autodeclare = 1;
int libmode = 0;

char * main_path = NULL;

char * appexename       = NULL;
char * appexepath       = NULL;
char * appexefullpath   = NULL;

/* --------------------------------------------------------------------------- */

static char timebuff[11]; /* YYYY/MM/DD or HH:MM:SS */
static char _tmp[128];

/* --------------------------------------------------------------------------- */

int main( int argc, char *argv[] )
{
    time_t curtime;
    struct tm *loctime;
    int value, code;
    char * d, *d1;

    char * sourcefile = 0;
    char basepathname[__MAX_PATH] = "";
    char dcbname[__MAX_PATH] = "";
    char stubname[__MAX_PATH] = "";
    const char * nativename = NULL;   /* --native: write the processes as C */
    const char * projectdir = NULL;   /* --project: a C project of the program (native_project.c) */
    const char * checkoutdir = NULL;  /* --bennugd: the checkout that project builds with */
    int standalone = 0;               /* --standalone: the game builds without the interpreter */
    char projectc[__MAX_PATH] = "";
    char projectname[__MAX_PATH] = "";
    int output_given = 0;
    char importname[__MAX_PATH] = "";
    char compilerimport[__MAX_PATH] = "";
    int i, j;
    char *ptr;

    /* get my executable name */
    ptr = argv[0] + strlen( argv[0] );
    while ( ptr > argv[0] && ptr[-1] != '\\' && ptr[-1] != '/' ) ptr-- ;
    appexename = strdup( ptr );

    for ( i = 1 ; i < argc ; i++ )
    {
        if ( !strcmp( argv[i], "-v" ) || !strcmp( argv[i], "--version" ) )
        {
            printf( BGDC_VERSION "\n" );
            return 0;
        }
    }

    /* get executable full pathname  */
    appexefullpath = getfullpath( argv[0] );
    if ( !appexefullpath ) appexefullpath = strdup( argv[0] ? argv[0] : "" );
    if ( ( !strchr( argv[0], '\\' ) && !strchr( argv[0], '/' ) ) && !file_exists( appexefullpath ) )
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

#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    /* get pathname of executable */
    ptr = strstr( appexefullpath, appexename );
    if ( !ptr )
    {
        ptr = appexefullpath + strlen( appexefullpath );
        while ( ptr > appexefullpath && ptr[-1] != '\\' && ptr[-1] != '/' ) ptr--;
    }
    appexepath = calloc( 1, ( size_t )( ptr - appexefullpath ) + 1 );
    strncpy( appexepath, appexefullpath, ptr - appexefullpath );

    printf( BGDC_VERSION "\n"
            "Bennu Game Development Compiler\n"
            "\n"
            "Copyright (c) 2006-2013 SplinterGU (Fenix/BennuGD)\n"
            "Copyright (c) 2002-2006 Fenix Team (Fenix)\n"
            "Copyright (c) 1999-2002 José Luis Cebrián Pagüe (Fenix)\n"
            "\n" );

    /* Default lang to EN */
    strcpy( langinfo, "EN" );
    /* LANG detect */
#ifdef _WIN32
    GetLocaleInfo( LOCALE_USER_DEFAULT, LOCALE_SABBREVCTRYNAME, langinfo, 64 );
    strlwr( langinfo );
#else
    if ( getenv( "LANG" ) != NULL && strlen( getenv( "LANG" ) ) >= 2 )
        strcpy( langinfo, getenv( "LANG" ) );
#endif
    langinfo[2] = 0;

    srand( time( NULL ) );

    /* build error messages list */
    err_buildErrorTable();

    /* Editor support (bgdc-lsp). Read first: built-in symbols are recorded as they load. */
    for ( i = 1 ; i < argc ; i++ )
    {
        if ( !strcmp( argv[i], "--symbols" ) && i + 1 < argc ) symbols_set_output( argv[++i] );
        else if ( !strcmp( argv[i], "--overlay" ) && i + 2 < argc )
        {
            symbols_add_overlay( argv[i + 1], argv[i + 2] );
            i += 2;
        }
    }

    init_c_type();
    identifier_init();
    constants_init();
    string_init();
    compile_init();

    mainproc = procdef_new( procdef_getid(), identifier_search_or_add( "MAIN" ) ) ;

    /* Init vars */

    char tmp_version[ 32 ];
    sprintf( tmp_version, "\"%s\"", VERSION );
    add_simple_define( "COMPILER_VERSION", tmp_version );
    add_simple_define( "__VERSION__", tmp_version );

    curtime = time( NULL ); /* Get the current time. */
    loctime = localtime( &curtime ); /* Convert it to local time representation. */

    strftime( timebuff, sizeof( timebuff ), "%Y/%m/%d", loctime );
    value = string_new( timebuff );
    code = identifier_search_or_add( "__DATE__" ) ;
    constants_add( code, typedef_new( TYPE_STRING ), value ) ;

    strftime( timebuff, sizeof( timebuff ), "%H:%M:%S", loctime );
    value = string_new( timebuff );
    code = identifier_search_or_add( "__TIME__" ) ;
    constants_add( code, typedef_new( TYPE_STRING ), value ) ;
/*
    value = string_new( VERSION );
    code = identifier_search_or_add( "__VERSION__" ) ;
    constants_add( code, typedef_new( TYPE_STRING ), value ) ;
    code = identifier_search_or_add( "COMPILER_VERSION" ) ;
    constants_add( code, typedef_new( TYPE_STRING ), value ) ;
*/
    strcpy( _tmp, VERSION );
    d = strchr( _tmp, '.' );
    if ( d )
    {
        *d = '\0';
        add_simple_define( "__BGD__", _tmp );
        d1 = d + 1;
        d = strchr( d1, '.' );
        if ( d )
        {
            *d = '\0';
            add_simple_define( "__BGD_MINOR__", d1 );
            add_simple_define( "__BGD_PATCHLEVEL__", d + 1 );
        }
        else
        {
            add_simple_define( "__BGD_MINOR__", d1 );
            add_simple_define( "__BGD_PATCHLEVEL__", "0" );
        }
    }
    else
    {
        add_simple_define( "__BGD__", _tmp );
        add_simple_define( "__BGD_MINOR__", "0" );
        add_simple_define( "__BGD_PATCHLEVEL__", "0" );
    }

    memset( &dcb, 0, sizeof( dcb ) );

    core_init();
    sysproc_init();

    /* Get command line parameters */

    for ( i = 1 ; i < argc ; i++ )
    {
        if ( argv[i][0] == '-' )
        {
            if ( !strcmp( argv[i], "--pedantic" ) )
            {
                autodeclare = 0 ;
                continue;
            }

            if ( !strcmp( argv[i], "--libmode" ) )
            {
                libmode = 1 ;
                continue;
            }

            if ( !strcmp( argv[i], "--native" ) )
            {
                if ( i == argc - 1 )
                {
                    printf( "ERROR: --native needs the name of the C file\n" );
                    exit( 1 );
                }
                nativename = argv[++i];
                continue;
            }

            if ( !strcmp( argv[i], "--standalone" ) )
            {
                standalone = 1;
                continue;
            }

            if ( !strcmp( argv[i], "--project" ) || !strcmp( argv[i], "--bennugd" ) )
            {
                if ( i == argc - 1 )
                {
                    printf( "ERROR: %s needs a folder\n", argv[i] );
                    exit( 1 );
                }
                if ( argv[i][2] == 'p' ) projectdir = argv[++i];
                else checkoutdir = argv[++i];
                continue;
            }

            /* Read before this loop. */
            if ( !strcmp( argv[i], "--symbols" ) )
            {
                i++ ;
                continue;
            }

            if ( !strcmp( argv[i], "--overlay" ) )
            {
                i += 2 ;
                continue;
            }

            j = 1;
            while ( argv[i][j] )
            {
                if ( argv[i][j] == 'd' )
                {
                    if ( argv[i][j + 1] >= '0' && argv[i][j + 1] <= '9' )
                    {
                        debug = atoi( &argv[i][j + 1] );
                    }
                    else
                    {
                        debug = 1;
                    }
                }

                if ( argv[i][j] == 'o' )
                {
                    output_given = 1;
                    if ( argv[i][j + 1] )
                        strncpy( dcbname, &argv[i][j + 1], sizeof( dcbname ) );
                    else if ( argv[i + 1] && argv[i + 1][0] != '-' )
                        strncpy( dcbname, argv[++i], sizeof( dcbname ) );
                    break;
                }

                if ( argv[i][j] == 'c' ) dos_chars = 1;

                if ( argv[i][j] == 'a' ) autoinclude = 1;

                if ( argv[i][j] == 'g' ) dcb_options |= DCB_DEBUG;

                if ( argv[i][j] == 'p' ) autodeclare = 0 ;

                if ( argv[i][j] == 's' )
                {
                    /* -s "stub": Use a stub */

                    if ( argv[i][j + 1] )
                        strncpy( stubname, &argv[i][j + 1], __MAX_PATH );
                    else if ( argv[i + 1] && argv[i + 1][0] != '-' )
                        strncpy( stubname, argv[++i], __MAX_PATH );
                    break;
                }

                if ( argv[i][j] == 'f' )
                {
                    /* -f "file": Embed a file to the DCB */

                    if ( argv[i][j + 1] )
                        dcb_add_file( &argv[i][j + 1] );
                    else while ( argv[i + 1] )
                        {
                            if ( argv[i + 1][0] == '-' ) break;
                            dcb_add_file( argv[i + 1] );
                            i++;
                        }
                    break;
                }

                if ( argv[i][j] == 'i' )
                {
                    /* -i "path": add a file to the path for include files */

                    if ( argv[i][j + 1] == 0 )
                    {
                        if ( i == argc - 1 )
                        {
                            printf( MSG_DIRECTORY_MISSING "\n" );
                            exit( 1 );
                        }
                        file_addp( argv[i + 1] );
                        i++;
                        break;
                    }
                    file_addp( &argv[i][j + 1] );
                    break;
                }

                if ( argv[i][j] == 'l' )
                {
                    /* -lLANG:  Set the language for errors and messages */

                    if ( argv[i][j + 1] == 0 )
                    {
                        if ( i != argc - 1 )
                        {
                            strcpy( langinfo, argv[i + 1] );
                        }
                        i++;
                        break;
                    }
                    strcpy( langinfo, &argv[i][j + 1] );
                    break;
                }

                if ( argv[i][j] == 'D' )
                {
                    char * macro = NULL ;
                    char * text = NULL ;

                    /* -D<macro>=<text> */

                    if ( argv[i][j + 1] )
                    {
                        macro = strdup( &argv[i][j + 1] );
                    }
                    else
                    {
                        if ( argv[i + 1][0] == '-' ) break;
                        macro = strdup( argv[i + 1] );
                        i++;
                    }

                    if (( text = strchr( macro, '=' ) ) )
                    {
                        * text = '\0';
                        text++;
                    }
                    else
                    {
                        text = "";
                    }

                    add_simple_define( macro, text );
                    free( macro );
                    break;
                }

                if ( argv[i][j] == 'C' )
                {
                    if ( argv[i][j + 1] == 'a' ) autodeclare = 1 ;
                    break;
                }

                if ( argv[i][j] == 'L' )
                {
                    int r = 1;
                    char * f;
                    if ( argv[i][j + 1] )
                        r = dcb_load_lib( ( f = &argv[i][j + 1] ) );
                    else if ( argv[i + 1] && argv[i + 1][0] != '-' )
                    {
                        r = dcb_load_lib( ( f = argv[i + 1] ) );
                        i++;
                    }

                    switch ( r )
                    {
                        case    0:
                                printf( "ERROR: %s doesn't exist or isn't version DCB compatible\n", f ) ;
                                exit( -1 );

                        case    -1:
                                printf( "ERROR: %s isn't 7.10 DCB version, you need a 7.10 version or greater for use this feature\n", f ) ;
                                exit( -1 );
                    }
                    break;
                }

                j++;
            }
        }
        else
        {
/*
            if ( sourcefile )
            {
                printf( MSG_TOO_MANY_FILES "\n" );
                return 0;
            }
*/
            char * p, * pathend = NULL;

            sourcefile = argv[i];
            p = main_path = strdup( argv[i] );
            while ( p && *p )
            {
                if ( *p == ':' || *p == '\\' || *p == '/' ) pathend = p;
                p++;
            }
            if ( pathend )
            {
                *( pathend + 1 ) = '\0';
                file_addp( main_path );
            }
            else
            {
                free( main_path );
                main_path = getcwd( malloc( __MAX_PATH ), __MAX_PATH );
                if ( main_path )
                {
                    strcat( main_path, PATH_SEP );
                }
                else
                {
                    main_path = strdup( "./" );
                }
            }

            /* Files names */

            strcpy( basepathname, sourcefile );
            REMOVE_EXT( basepathname );

            /* Default compiler imports */
            strcpy( compilerimport, argv[0] );
#ifdef _WIN32
            REMOVE_EXT( compilerimport );
#endif
            strcat( compilerimport, ".imp" );
            import_files( compilerimport );
            strcat( compilerimport, "ort" ); /* name.import */
            import_files( compilerimport );

            /* Project imports */
            strcpy( importname, basepathname ); strcat( importname, ".imp" );
            import_files( importname );

            strcat( importname, "ort" ); /* name.import */
            import_files( importname );

            /* Load Main Source File */
            load_file( sourcefile );

            if ( !dcbname[0] )
            {
                strcpy( dcbname, basepathname ); strcat( dcbname, !libmode ? ".dcb" : ".dcl" );
            }
        }
    }

    if ( !sourcefile )
    {
        printf( MSG_USING
                MSG_OPTION_D
                MSG_OPTIONS
                MSG_LICENSE, argv[0] );
        return 0;
    }

    /* --project: the C goes to <dir>/src/<name>.c, the DCB to <dir>/<name>.dcb
       unless -o says otherwise. */
    if ( projectdir )
    {
        const char * base = basepathname + strlen( basepathname );

        if ( nativename || libmode )
        {
            printf( "ERROR: --project can't be used with %s\n", nativename ? "--native" : "--libmode" );
            return 1;
        }
        while ( base > basepathname && base[-1] != '/' && base[-1] != '\\' ) base--;
        snprintf( projectname, sizeof( projectname ), "%s", base );
        snprintf( projectc, sizeof( projectc ), "%s/src", projectdir );
        if ( !native_project_mkdir( projectc ) )
        {
            printf( "ERROR: can't make %s\n", projectc );
            return 1;
        }
        snprintf( projectc, sizeof( projectc ), "%s/src/%s.c", projectdir, projectname );
        nativename = projectc;
        if ( !output_given ) snprintf( dcbname, sizeof( dcbname ), "%s/%s.dcb", projectdir, projectname );
    }

    if ( standalone && !nativename )
    {
        printf( "ERROR: --standalone needs --native or --project\n" );
        return 1;
    }

    /* --native embeds the DCB in the C, read back from the file dcb_save writes. */
    if ( nativename && stubname[0] != 0 )
    {
        printf( "ERROR: --%s can't be used with -s: the native game holds its DCB\n", projectdir ? "project" : "native" );
        return 1;
    }

    compile_program();

    /* An analysis for an editor writes no DCB. */
    if ( symbols_enabled )
    {
        symbols_write( 1 );
        err_destroyErrorTable();
        return 0;
    }

    if ( stubname[0] != 0 )
    {
        if ( !file_exists( stubname ) )
        {
#ifdef _WIN32
            char exepath[__MAX_PATH];

            GetModuleFileName( NULL, exepath, sizeof( exepath ) );
            PathRemoveFileSpec( exepath );
            strcat( exepath, "\\" );
            memmove( stubname + strlen( exepath ), stubname, strlen( stubname ) + 1 );
            memcpy( stubname, exepath, strlen( exepath ) );
#else
            const char * ptr = argv[0] + strlen( argv[0] );
            while ( ptr > argv[0] && *ptr != '\\' && *ptr != '/' ) ptr--;
            if ( *ptr == '\\' || *ptr == '/' ) ptr++;
            if ( ptr > argv[0] )
            {
                memmove( stubname + ( ptr - argv[0] ), stubname, strlen( stubname ) + 1 );
                memcpy( stubname, argv[0], ptr - argv[0] );
            }
#endif
            if ( !file_exists( stubname ) )
            {
#ifdef _WIN32
                strcat( stubname, ".exe" );
                if ( !file_exists( stubname ) )
                {
#endif
                    compile_error( "Can't open stub file %s", stubname );
#ifdef _WIN32
                    return -1;
                }
#endif

            }
        }

        REMOVE_EXT( dcbname );
#ifdef _WIN32
        strcat( dcbname, ".exe" );
#endif
        dcb_save( dcbname, dcb_options, stubname );
    }
    else
    {
        dcb_save( dcbname, dcb_options, NULL );
    }

    if ( nativename && !native_c_write( nativename, sourcefile, dcbname ) )
    {
        err_destroyErrorTable();
        return 1;
    }

    /* Without the interpreter, every instruction must be C: the C written
       stays, and says which processes are not (above, and in it). */
    if ( standalone && native_c_untranslated() )
    {
        printf( "ERROR: --standalone: %d instructions are left to the interpreter; the game needs bgdi's runtime\n",
                native_c_untranslated() );
        err_destroyErrorTable();
        return 1;
    }

    if ( projectdir && !native_project_write( projectdir, projectname, sourcefile, checkoutdir, standalone ) )
    {
        err_destroyErrorTable();
        return 1;
    }

    /* destroy error messages list */
    err_destroyErrorTable();

    return 0;
}

/* --------------------------------------------------------------------------- */
