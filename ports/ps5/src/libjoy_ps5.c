#include <stdint.h>
#include <string.h>

#include <SDL3/SDL.h>

#include "key2joy.h"
#include "ps5_platform.h"
#include "libjoy_ps5.h"

#define PS5_JOY_MAX 4

static ScePadData ps5_joy_state[ PS5_JOY_MAX ];
static int ps5_joy_connected[ PS5_JOY_MAX ];

static int ps5_name_eq( const char * a, const char * b )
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

static uint32_t ps5_mask( const char * name )
{
    static const struct { const char * name; uint32_t mask; } table[] = {
        { "up", SCE_PAD_BUTTON_UP },
        { "down", SCE_PAD_BUTTON_DOWN },
        { "left", SCE_PAD_BUTTON_LEFT },
        { "right", SCE_PAD_BUTTON_RIGHT },
        { "cross", SCE_PAD_BUTTON_CROSS },
        { "circle", SCE_PAD_BUTTON_CIRCLE },
        { "square", SCE_PAD_BUTTON_SQUARE },
        { "triangle", SCE_PAD_BUTTON_TRIANGLE },
        { "l1", SCE_PAD_BUTTON_L1 },
        { "r1", SCE_PAD_BUTTON_R1 },
        { "l2", SCE_PAD_BUTTON_L2 },
        { "r2", SCE_PAD_BUTTON_R2 },
        { "options", SCE_PAD_BUTTON_OPTIONS },
        { "touch", SCE_PAD_BUTTON_TOUCH_PAD },
        { "l3", SCE_PAD_BUTTON_L3 },
        { "r3", SCE_PAD_BUTTON_R3 }
    };
    int i;

    if ( !name ) return 0;
    for ( i = 0; i < ( int )( sizeof( table ) / sizeof( table[ 0 ] ) ); i++ )
        if ( ps5_name_eq( name, table[ i ].name ) )
            return table[ i ].mask;
    return 0;
}

static int ps5_joy_valid( int joy )
{
    return joy >= 0 && joy < ps5_platform_pad_count() && joy < PS5_JOY_MAX;
}

void libjoy_ps5_pump( void )
{
    int i, n;

    key2joy_load_platform( "ps5" );
    n = ps5_platform_pad_count();
    if ( n > PS5_JOY_MAX )
        n = PS5_JOY_MAX;
    for ( i = 0; i < PS5_JOY_MAX; i++ )
    {
        memset( &ps5_joy_state[ i ], 0, sizeof( ps5_joy_state[ i ] ) );
        ps5_joy_connected[ i ] = 0;
    }
    for ( i = 0; i < n; i++ )
        ps5_joy_connected[ i ] = ps5_platform_read_pad_index( i, &ps5_joy_state[ i ] ) == 0;
}

void libjoy_ps5_module_initialize( void )
{
    ps5_platform_initialize();
    libjoy_ps5_pump();
}

void libjoy_ps5_module_finalize( void )
{
    memset( ps5_joy_connected, 0, sizeof( ps5_joy_connected ) );
}

int libjoy_ps5_num( void )
{
    int i, n = 0;
    int count = ps5_platform_pad_count();
    if ( count > PS5_JOY_MAX )
        count = PS5_JOY_MAX;
    for ( i = 0; i < count; i++ )
        if ( ps5_joy_connected[ i ] )
            n = i + 1;
    return n;
}

const char * libjoy_ps5_name( int joy )
{
    return ps5_joy_valid( joy ) ? "DualSense" : "";
}

int libjoy_ps5_buttons( int joy )
{
    if ( !ps5_joy_valid( joy ) || !ps5_joy_connected[ joy ] )
        return 0;
    if ( key2joy_joy_defined( joy ) )
        return key2joy_joy_buttons( joy );
    return 0;
}

int libjoy_ps5_axes( int joy )
{
    if ( !ps5_joy_valid( joy ) || !ps5_joy_connected[ joy ] )
        return 0;
    if ( key2joy_joy_defined( joy ) )
        return key2joy_joy_axes( joy );
    return 0;
}

int libjoy_ps5_hats( int joy )
{
    return ps5_joy_valid( joy ) && ps5_joy_connected[ joy ] ? 1 : 0;
}

int libjoy_ps5_get_button( int joy, int button )
{
    uint32_t mask;

    if ( !ps5_joy_valid( joy ) || !ps5_joy_connected[ joy ] || !key2joy_joy_defined( joy ) )
        return 0;
    mask = ps5_mask( key2joy_joy_button( joy, button ) );
    return ( ps5_joy_state[ joy ].buttons & mask ) != 0;
}

static int ps5_axis( uint8_t value )
{
    return ( ( int ) value - 128 ) * 256;
}

static int ps5_axis_named( const ScePadData * pad, const char * name )
{
    if ( !name )
        return 0;
    if ( ps5_name_eq( name, "lstick.x" ) ) return ps5_axis( pad->leftStick.x );
    if ( ps5_name_eq( name, "lstick.y" ) ) return ps5_axis( pad->leftStick.y );
    if ( ps5_name_eq( name, "rstick.x" ) ) return ps5_axis( pad->rightStick.x );
    if ( ps5_name_eq( name, "rstick.y" ) ) return ps5_axis( pad->rightStick.y );
    return 0;
}

int libjoy_ps5_get_position( int joy, int axis )
{
    if ( !ps5_joy_valid( joy ) || !ps5_joy_connected[ joy ] )
        return 0;
    if ( !key2joy_joy_defined( joy ) )
        return 0;
    return ps5_axis_named( &ps5_joy_state[ joy ], key2joy_joy_axis( joy, axis ) );
}

int libjoy_ps5_get_hat( int joy, int hat )
{
    int value = SDL_HAT_CENTERED;
    uint32_t buttons;

    if ( !ps5_joy_valid( joy ) || !ps5_joy_connected[ joy ] || hat != 0 )
        return value;
    buttons = ps5_joy_state[ joy ].buttons;
    if ( buttons & SCE_PAD_BUTTON_UP ) value |= SDL_HAT_UP;
    if ( buttons & SCE_PAD_BUTTON_DOWN ) value |= SDL_HAT_DOWN;
    if ( buttons & SCE_PAD_BUTTON_LEFT ) value |= SDL_HAT_LEFT;
    if ( buttons & SCE_PAD_BUTTON_RIGHT ) value |= SDL_HAT_RIGHT;
    return value;
}

int libjoy_ps5_get_accel( int joy, int * x, int * y, int * z )
{
    ( void ) joy;
    ( void ) x;
    ( void ) y;
    ( void ) z;
    return -1;
}
