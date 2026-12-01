#include <stdint.h>
#include <string.h>

#include <SDL3/SDL.h>
#include <orbis/Pad.h>

#include "key2joy.h"
#include "ps4_platform.h"
#include "libjoy_ps4.h"

#define PS4_JOY_MAX 4

static OrbisPadData ps4_joy_state[ PS4_JOY_MAX ];
static int ps4_joy_connected[ PS4_JOY_MAX ];

static int ps4_name_eq( const char * a, const char * b )
{
    while ( *a && *b )
    {
        char ca = *a;
        char cb = *b;
        if ( ca >= 'A' && ca <= 'Z' ) ca = ( char )( ca + 32 );
        if ( cb >= 'A' && cb <= 'Z' ) cb = ( char )( cb + 32 );
        if ( ca != cb ) return 0;
        a++;
        b++;
    }
    return *a == 0 && *b == 0;
}

static uint32_t ps4_mask( const char * name )
{
    static const struct { const char * name; uint32_t mask; } table[] = {
        { "up", ORBIS_PAD_BUTTON_UP },
        { "down", ORBIS_PAD_BUTTON_DOWN },
        { "left", ORBIS_PAD_BUTTON_LEFT },
        { "right", ORBIS_PAD_BUTTON_RIGHT },
        { "cross", ORBIS_PAD_BUTTON_CROSS },
        { "circle", ORBIS_PAD_BUTTON_CIRCLE },
        { "square", ORBIS_PAD_BUTTON_SQUARE },
        { "triangle", ORBIS_PAD_BUTTON_TRIANGLE },
        { "l1", ORBIS_PAD_BUTTON_L1 },
        { "r1", ORBIS_PAD_BUTTON_R1 },
        { "l2", ORBIS_PAD_BUTTON_L2 },
        { "r2", ORBIS_PAD_BUTTON_R2 },
        { "options", ORBIS_PAD_BUTTON_OPTIONS },
        { "touch", ORBIS_PAD_BUTTON_TOUCH_PAD },
        { "l3", ORBIS_PAD_BUTTON_L3 },
        { "r3", ORBIS_PAD_BUTTON_R3 }
    };
    int i;

    if ( !name ) return 0;
    for ( i = 0; i < ( int )( sizeof( table ) / sizeof( table[ 0 ] ) ); i++ )
        if ( ps4_name_eq( name, table[ i ].name ) )
            return table[ i ].mask;
    return 0;
}

static int ps4_joy_valid( int joy )
{
    return joy >= 0 && joy < ps4_platform_pad_count() && joy < PS4_JOY_MAX;
}

void libjoy_ps4_pump( void )
{
    int i, n;

    key2joy_load_platform( "ps4" );
    n = ps4_platform_pad_count();
    if ( n > PS4_JOY_MAX )
        n = PS4_JOY_MAX;
    for ( i = 0; i < PS4_JOY_MAX; i++ )
    {
        memset( &ps4_joy_state[ i ], 0, sizeof( ps4_joy_state[ i ] ) );
        ps4_joy_connected[ i ] = 0;
    }
    for ( i = 0; i < n; i++ )
        ps4_joy_connected[ i ] = ps4_platform_read_pad_index( i, &ps4_joy_state[ i ] ) == 0;
}

void libjoy_ps4_module_initialize( void )
{
    ps4_platform_initialize();
    libjoy_ps4_pump();
}

void libjoy_ps4_module_finalize( void )
{
    memset( ps4_joy_connected, 0, sizeof( ps4_joy_connected ) );
}

int libjoy_ps4_num( void )
{
    int i, n = 0;
    int count = ps4_platform_pad_count();
    if ( count > PS4_JOY_MAX )
        count = PS4_JOY_MAX;
    for ( i = 0; i < count; i++ )
        if ( ps4_joy_connected[ i ] )
            n = i + 1;
    return n;
}

const char * libjoy_ps4_name( int joy )
{
    return ps4_joy_valid( joy ) ? "DualShock 4" : "";
}

int libjoy_ps4_buttons( int joy )
{
    if ( !ps4_joy_valid( joy ) || !ps4_joy_connected[ joy ] )
        return 0;
    if ( key2joy_joy_defined( joy ) )
        return key2joy_joy_buttons( joy );
    return 0;
}

int libjoy_ps4_axes( int joy )
{
    if ( !ps4_joy_valid( joy ) || !ps4_joy_connected[ joy ] )
        return 0;
    if ( key2joy_joy_defined( joy ) )
        return key2joy_joy_axes( joy );
    return 0;
}

int libjoy_ps4_hats( int joy )
{
    return ps4_joy_valid( joy ) && ps4_joy_connected[ joy ] ? 1 : 0;
}

int libjoy_ps4_get_button( int joy, int button )
{
    uint32_t mask;

    if ( !ps4_joy_valid( joy ) || !ps4_joy_connected[ joy ] || !key2joy_joy_defined( joy ) )
        return 0;
    mask = ps4_mask( key2joy_joy_button( joy, button ) );
    return ( ps4_joy_state[ joy ].buttons & mask ) != 0;
}

static int ps4_axis( uint8_t value )
{
    return ( ( int ) value - 128 ) * 256;
}

static int ps4_axis_named( const OrbisPadData * pad, const char * name )
{
    if ( !name )
        return 0;
    if ( ps4_name_eq( name, "lstick.x" ) ) return ps4_axis( pad->leftStick.x );
    if ( ps4_name_eq( name, "lstick.y" ) ) return ps4_axis( pad->leftStick.y );
    if ( ps4_name_eq( name, "rstick.x" ) ) return ps4_axis( pad->rightStick.x );
    if ( ps4_name_eq( name, "rstick.y" ) ) return ps4_axis( pad->rightStick.y );
    return 0;
}

int libjoy_ps4_get_position( int joy, int axis )
{
    if ( !ps4_joy_valid( joy ) || !ps4_joy_connected[ joy ] )
        return 0;
    if ( !key2joy_joy_defined( joy ) )
        return 0;
    return ps4_axis_named( &ps4_joy_state[ joy ], key2joy_joy_axis( joy, axis ) );
}

int libjoy_ps4_get_hat( int joy, int hat )
{
    int value = SDL_HAT_CENTERED;
    uint32_t buttons;

    if ( !ps4_joy_valid( joy ) || !ps4_joy_connected[ joy ] || hat != 0 )
        return value;
    buttons = ps4_joy_state[ joy ].buttons;
    if ( buttons & ORBIS_PAD_BUTTON_UP ) value |= SDL_HAT_UP;
    if ( buttons & ORBIS_PAD_BUTTON_DOWN ) value |= SDL_HAT_DOWN;
    if ( buttons & ORBIS_PAD_BUTTON_LEFT ) value |= SDL_HAT_LEFT;
    if ( buttons & ORBIS_PAD_BUTTON_RIGHT ) value |= SDL_HAT_RIGHT;
    return value;
}

int libjoy_ps4_get_accel( int joy, int * x, int * y, int * z )
{
    ( void ) joy;
    ( void ) x;
    ( void ) y;
    ( void ) z;
    return -1;
}
