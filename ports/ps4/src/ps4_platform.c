/* Shared OpenOrbis UserService and Pad lifecycle for PS4 input modules. */

#include <stdint.h>
#include <string.h>

#include <orbis/Pad.h>
#include <orbis/UserService.h>
#include <orbis/libkernel.h>

#include "ps4_platform.h"

#define PS4_PAD_SLOTS 4

typedef struct
{
    int handle;
    int32_t user;
    int index;
} Ps4Pad;

static Ps4Pad ps4_pads[ PS4_PAD_SLOTS ];
static int ps4_pad_count;
static int ps4_platform_initialized;

int ps4_platform_initialize( void )
{
    OrbisUserServiceInitializeParams params;
    int32_t user = 0;
    int result;

    OrbisUserServiceLoginUserIdList users;
    int32_t order[ PS4_PAD_SLOTS ];
    int nusers = 0;
    int index, n;

    if ( ps4_platform_initialized )
        return ps4_pad_count > 0 ? 0 : -1;
    ps4_platform_initialized = 1;
    for ( result = 0; result < PS4_PAD_SLOTS; result++ )
        ps4_pads[ result ].handle = -1;

    memset( &params, 0, sizeof( params ) );
    params.priority = ORBIS_KERNEL_PRIO_FIFO_LOWEST;
    sceUserServiceInitialize( &params );

    result = scePadInit();
    if ( result != 0 )
        return result;

    memset( &users, 0, sizeof( users ) );
    for ( result = 0; result < ORBIS_USER_SERVICE_MAX_LOGIN_USERS; result++ )
        users.userId[ result ] = ORBIS_USER_SERVICE_USER_ID_INVALID;
    sceUserServiceGetLoginUserIdList( &users );

    if ( sceUserServiceGetInitialUser( &user ) == 0 && user != ORBIS_USER_SERVICE_USER_ID_INVALID )
        order[ nusers++ ] = user;
    for ( result = 0; result < ORBIS_USER_SERVICE_MAX_LOGIN_USERS; result++ )
    {
        int32_t id = users.userId[ result ];
        int seen = 0;

        if ( id == ORBIS_USER_SERVICE_USER_ID_INVALID || id == ORBIS_USER_SERVICE_USER_ID_SYSTEM )
            continue;
        for ( n = 0; n < nusers; n++ )
            if ( order[ n ] == id )
                seen = 1;
        if ( !seen && nusers < PS4_PAD_SLOTS )
            order[ nusers++ ] = id;
    }

    /* Index 0 of each logged-in user is that user's controller. A higher
       index on the same user often repeats the first DualShock. */
    ps4_pad_count = 0;
    for ( index = 0; index < PS4_PAD_SLOTS; index++ )
    {
        for ( n = 0; n < nusers && ps4_pad_count < PS4_PAD_SLOTS; n++ )
        {
            int handle = scePadOpen( order[ n ], ORBIS_PAD_PORT_TYPE_STANDARD, index, NULL );

            if ( handle < 0 )
                continue;
            ps4_pads[ ps4_pad_count ].handle = handle;
            ps4_pads[ ps4_pad_count ].user = order[ n ];
            ps4_pads[ ps4_pad_count ].index = index;
            ps4_pad_count++;
        }
    }
    return ps4_pad_count > 0 ? 0 : -1;
}

static int ps4_read_raw( int index, OrbisPadData * data )
{
    if ( index < 0 || index >= ps4_pad_count || !data || ps4_pads[ index ].handle < 0 )
        return -1;
    if ( scePadReadState( ps4_pads[ index ].handle, data ) != 0 || !data->connected )
        return -1;
    return 0;
}

static uint64_t ps4_pad_address( int index )
{
    uint64_t addr = 0;

    if ( ps4_pads[ index ].handle >= 0 )
        scePadGetBluetoothAddress( ps4_pads[ index ].handle, &addr );
    return addr;
}

static int ps4_same_pad( const OrbisPadData * a, const OrbisPadData * b )
{
    return a->buttons == b->buttons
        && a->leftStick.x == b->leftStick.x
        && a->leftStick.y == b->leftStick.y
        && a->rightStick.x == b->rightStick.x
        && a->rightStick.y == b->rightStick.y
        && a->analogButtons.l2 == b->analogButtons.l2
        && a->analogButtons.r2 == b->analogButtons.r2;
}

static int ps4_pad_duplicate( int index, const OrbisPadData * data )
{
    uint64_t addr;
    int i;

    addr = ps4_pad_address( index );
    for ( i = 0; i < index; i++ )
    {
        OrbisPadData earlier;
        uint64_t other;

        if ( ps4_read_raw( i, &earlier ) != 0 )
            continue;
        other = ps4_pad_address( i );
        if ( addr != 0 && other == addr )
            return 1;
        /* No address: only an extra index of the same user can be the copy.
           Another logged-in user's pad stays, even while both sit idle. */
        if ( addr == 0 && ps4_pads[ index ].index > 0
            && ps4_pads[ index ].user == ps4_pads[ i ].user
            && ps4_same_pad( &earlier, data ) )
            return 1;
    }
    return 0;
}

int ps4_platform_pad_handle( void )
{
    return ps4_pad_count > 0 ? ps4_pads[ 0 ].handle : -1;
}

int ps4_platform_pad_count( void )
{
    return ps4_pad_count;
}

int ps4_platform_read_pad_index( int index, OrbisPadData * data )
{
    if ( ps4_read_raw( index, data ) != 0 )
        return -1;
    /* scePadOpen on an empty index still comes back connected and repeats
       the only DualShock. That second slot is what SoRR uses as player 2. */
    if ( ps4_pad_duplicate( index, data ) )
        return -1;
    return 0;
}

int ps4_platform_read_pad( OrbisPadData * data )
{
    return ps4_platform_read_pad_index( 0, data );
}

int ps4_platform_get_ticks_ms( void )
{
    return ( int )( sceKernelGetProcessTime() / 1000 );
}

void ps4_platform_delay_ms( int delay )
{
    if ( delay > 0 )
        sceKernelUsleep( ( uint32_t ) delay * 1000u );
}
