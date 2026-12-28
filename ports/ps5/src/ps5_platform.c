/* Shared UserService and Pad lifecycle for PS5 input modules. */

#include <string.h>

#include "ps5_platform.h"

#define PS5_PAD_SLOTS 4

typedef struct
{
    int handle;
    int user;
    int index;
} Ps5Pad;

static Ps5Pad ps5_pads[ PS5_PAD_SLOTS ];
static int ps5_pad_count;
static int ps5_platform_initialized;

static int ps5_user_ok( int user )
{
    return user != SCE_USER_SERVICE_USER_ID_INVALID && user != SCE_USER_SERVICE_USER_ID_SYSTEM;
}

int ps5_platform_initialize( void )
{
    SceUserServiceLoginUserIdList users;
    int order[ PS5_PAD_SLOTS ];
    int nusers = 0;
    int user = 0;
    int result, n;

    if ( ps5_platform_initialized )
        return ps5_pad_count > 0 ? 0 : -1;
    ps5_platform_initialized = 1;
    for ( result = 0; result < PS5_PAD_SLOTS; result++ )
        ps5_pads[ result ].handle = -1;

    sceSystemServiceHideSplashScreen();
    sceUserServiceInitialize( NULL );

    result = scePadInit();
    if ( result != 0 )
        return result;

    memset( &users, 0, sizeof( users ) );
    for ( result = 0; result < SCE_USER_SERVICE_MAX_LOGIN_USERS; result++ )
        users.userId[ result ] = SCE_USER_SERVICE_USER_ID_INVALID;
    sceUserServiceGetLoginUserIdList( &users );

    if ( sceUserServiceGetInitialUser( &user ) == 0 || sceUserServiceGetForegroundUser( &user ) == 0 )
        if ( ps5_user_ok( user ) )
            order[ nusers++ ] = user;
    for ( result = 0; result < SCE_USER_SERVICE_MAX_LOGIN_USERS; result++ )
    {
        int id = users.userId[ result ];
        int seen = 0;

        if ( !ps5_user_ok( id ) )
            continue;
        for ( n = 0; n < nusers; n++ )
            if ( order[ n ] == id )
                seen = 1;
        if ( !seen && nusers < PS5_PAD_SLOTS )
            order[ nusers++ ] = id;
    }
    if ( nusers == 0 )
        order[ nusers++ ] = SCE_USER_SERVICE_USER_ID_SYSTEM;

    /* One pad per logged-in user. A higher index repeats that DualSense and
       SoRR only assigns player 2 when the joystick count is exactly 2. */
    ps5_pad_count = 0;
    for ( n = 0; n < nusers && ps5_pad_count < PS5_PAD_SLOTS; n++ )
    {
        int handle = scePadOpen( order[ n ], SCE_PAD_PORT_TYPE_STANDARD, 0, NULL );

        if ( handle < 0 )
            continue;
        ps5_pads[ ps5_pad_count ].handle = handle;
        ps5_pads[ ps5_pad_count ].user = order[ n ];
        ps5_pads[ ps5_pad_count ].index = 0;
        ps5_pad_count++;
    }
    return ps5_pad_count > 0 ? 0 : -1;
}

static int ps5_read_raw( int index, ScePadData * data )
{
    if ( index < 0 || index >= ps5_pad_count || !data || ps5_pads[ index ].handle < 0 )
        return -1;
    if ( scePadReadState( ps5_pads[ index ].handle, data ) != 0 )
        return -1;
    return 0;
}

static int ps5_pad_duplicate( int index, const ScePadData * data )
{
    int i;

    ( void ) data;
    if ( ps5_pads[ index ].index <= 0 )
        return 0;
    for ( i = 0; i < index; i++ )
        if ( ps5_pads[ index ].user == ps5_pads[ i ].user )
            return 1;
    return 0;
}

int ps5_platform_pad_handle( void )
{
    return ps5_pad_count > 0 ? ps5_pads[ 0 ].handle : -1;
}

int ps5_platform_pad_count( void )
{
    return ps5_pad_count;
}

int ps5_platform_read_pad_index( int index, ScePadData * data )
{
    if ( ps5_read_raw( index, data ) != 0 )
        return -1;
    /* An empty scePadOpen repeats the only DualSense, which SoRR reads as player 2. */
    if ( ps5_pad_duplicate( index, data ) )
        return -1;
    return 0;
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
