/* Shared OpenOrbis UserService and Pad lifecycle for PS4 input modules. */

#include <stdint.h>
#include <string.h>

#include <orbis/Pad.h>
#include <orbis/UserService.h>
#include <orbis/libkernel.h>

#include "ps4_platform.h"

#define PS4_PAD_SLOTS 4

static int ps4_pad_handles[ PS4_PAD_SLOTS ];
static int ps4_pad_count;
static int ps4_platform_initialized;

int ps4_platform_initialize( void )
{
    OrbisUserServiceInitializeParams params;
    int32_t user = 0;
    int result;

    if ( ps4_platform_initialized )
        return ps4_pad_count > 0 ? 0 : -1;
    ps4_platform_initialized = 1;
    for ( result = 0; result < PS4_PAD_SLOTS; result++ )
        ps4_pad_handles[ result ] = -1;

    memset( &params, 0, sizeof( params ) );
    params.priority = ORBIS_KERNEL_PRIO_FIFO_LOWEST;
    sceUserServiceInitialize( &params );

    result = scePadInit();
    if ( result != 0 )
        return result;

    result = sceUserServiceGetInitialUser( &user );
    if ( result != 0 )
        return result;

    ps4_pad_count = 0;
    for ( result = 0; result < PS4_PAD_SLOTS; result++ )
    {
        int handle = scePadOpen( user, ORBIS_PAD_PORT_TYPE_STANDARD, result, NULL );
        ps4_pad_handles[ result ] = handle;
        if ( handle >= 0 )
            ps4_pad_count = result + 1;
    }
    return ps4_pad_count > 0 ? 0 : -1;
}

static int ps4_read_raw( int index, OrbisPadData * data )
{
    if ( index < 0 || index >= ps4_pad_count || !data || ps4_pad_handles[ index ] < 0 )
        return -1;
    if ( scePadReadState( ps4_pad_handles[ index ], data ) != 0 || !data->connected )
        return -1;
    return 0;
}

static uint64_t ps4_pad_address( int index )
{
    uint64_t addr = 0;

    if ( ps4_pad_handles[ index ] >= 0 )
        scePadGetBluetoothAddress( ps4_pad_handles[ index ], &addr );
    return addr;
}

static int ps4_same_pad( const OrbisPadData * a, const OrbisPadData * b )
{
    int i, any = 0;

    for ( i = 0; i < ( int ) sizeof( a->ext ); i++ )
        if ( a->ext[ i ] || b->ext[ i ] )
            any = 1;
    if ( any && memcmp( a->ext, b->ext, sizeof( a->ext ) ) == 0 )
        return 1;
    return a->buttons == b->buttons
        && a->leftStick.x == b->leftStick.x
        && a->leftStick.y == b->leftStick.y
        && a->rightStick.x == b->rightStick.x
        && a->rightStick.y == b->rightStick.y;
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
        if ( addr == 0 && ps4_same_pad( &earlier, data ) )
            return 1;
    }
    return 0;
}

int ps4_platform_pad_handle( void )
{
    return ps4_pad_count > 0 ? ps4_pad_handles[ 0 ] : -1;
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
