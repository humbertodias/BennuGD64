/*
 * Nintendo Switch interpreter entry: RomFS, nxlink, default DCB search.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <switch.h>

#include "main_switch.h"
#include "files.h"
#include "bgd_platform.h"

static int switch_readable( const char * path )
{
    FILE * test;

    if ( !path || !path[0] )
        return 0;
    test = fopen( path, "rb" );
    if ( !test )
        return 0;
    fclose( test );
    return 1;
}

char * bgdi_switch_startup( int argc, char * argv[], int * standalone )
{
    static const char * sd_dcb = "sdmc:/switch/" BGD_PACKAGE_DIR "/main.dcb";
    static const char * bundled[] = {
        "romfs:/main.dcb", "main.dcb", NULL
    };
    int k;

    ( void ) argv;

    SDL_SetMainReady();
    romfsInit();
    fsdevMountSdmc();
    socketInitializeDefault();
    nxlinkStdio();

    if ( standalone )
        *standalone = 1;

    if ( argc >= 2 )
    {
        file_addp( "sdmc:/switch/" BGD_PACKAGE_DIR );
        file_addp( "romfs:/" );
        chdir( "romfs:/" );
        return NULL;
    }

    /* SD wins so a drop-in game replaces the RomFS hello without repacking. */
    if ( switch_readable( sd_dcb ) )
    {
        fprintf( stderr, "bgdi: sdmc main.dcb overrides the NRO\n" );
        file_addp( "sdmc:/switch/" BGD_PACKAGE_DIR );
        file_addp( "romfs:/" );
        chdir( "sdmc:/switch/" BGD_PACKAGE_DIR );
        return ( char * ) sd_dcb;
    }

    file_addp( "romfs:/" );
    file_addp( "sdmc:/switch/" BGD_PACKAGE_DIR );
    chdir( "romfs:/" );

    for ( k = 0 ; bundled[k] ; k++ )
    {
        if ( switch_readable( bundled[k] ) )
            return ( char * ) bundled[k];
    }

    return NULL;
}
