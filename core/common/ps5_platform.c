/* Shared UserService and Pad lifecycle for PS5 input modules. */

#include <string.h>

#include "ps5_platform.h"

#define PS5_PAD_SLOTS 4

static int ps5_pad_handles[ PS5_PAD_SLOTS ];
static int ps5_pad_count;
static int ps5_platform_initialized;

int ps5_platform_initialize( void )
{
    int user = 0;
    int result;

    if ( ps5_platform_initialized )
        return ps5_pad_count > 0 ? 0 : -1;
    ps5_platform_initialized = 1;
    for ( result = 0; result < PS5_PAD_SLOTS; result++ )
        ps5_pad_handles[ result ] = -1;

    sceSystemServiceHideSplashScreen();
    sceUserServiceInitialize( NULL );

    result = scePadInit();
    if ( result != 0 )
        return result;

    result = sceUserServiceGetInitialUser( &user );
    if ( result != 0 )
        result = sceUserServiceGetForegroundUser( &user );
    if ( result != 0 )
        user = 0xff;

    ps5_pad_count = 0;
    for ( result = 0; result < PS5_PAD_SLOTS; result++ )
    {
        int handle = scePadOpen( user, SCE_PAD_PORT_TYPE_STANDARD, result, NULL );
        if ( handle < 0 )
            break;
        ps5_pad_handles[ ps5_pad_count++ ] = handle;
    }
    return ps5_pad_count > 0 ? 0 : -1;
}

int ps5_platform_pad_handle( void )
{
    return ps5_pad_count > 0 ? ps5_pad_handles[ 0 ] : -1;
}

int ps5_platform_pad_count( void )
{
    return ps5_pad_count;
}

int ps5_platform_read_pad_index( int index, ScePadData * data )
{
    if ( index < 0 || index >= ps5_pad_count || !data )
        return -1;
    return scePadReadState( ps5_pad_handles[ index ], data );
}

int ps5_platform_read_pad( ScePadData * data )
{
    return ps5_platform_read_pad_index( 0, data );
}

int ps5_platform_get_ticks_ms( void )
{
    return ( int )( sceKernelGetProcessTime() / 1000 );
}

void ps5_platform_delay_ms( int delay )
{
    if ( delay > 0 )
        sceKernelUsleep( ( unsigned int ) delay * 1000u );
}
