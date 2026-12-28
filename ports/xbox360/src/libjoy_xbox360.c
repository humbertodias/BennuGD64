#include <string.h>

#include <SDL3/SDL.h>
#include <input/input.h>
#include <usb/usbmain.h>

#include "key2joy.h"
#include "libjoy_xbox360.h"

#define XBOX360_PADS 4

static struct controller_data_s xbox360_pad[XBOX360_PADS];
static int xbox360_connected[XBOX360_PADS];

static int xbox360_valid( int joy )
{
    return joy >= 0 && joy < XBOX360_PADS && xbox360_connected[joy];
}

static int xbox360_eq( const char * a, const char * b )
{
    if ( !a || !b ) return 0;
    while ( *a && *b )
    {
        char ca = *a, cb = *b;
        if ( ca >= 'A' && ca <= 'Z' ) ca = ( char )( ca + 32 );
        if ( cb >= 'A' && cb <= 'Z' ) cb = ( char )( cb + 32 );
        if ( ca != cb ) return 0;
        a++; b++;
    }
    return *a == 0 && *b == 0;
}

static int xbox360_named( const struct controller_data_s * p, const char * name )
{
    if ( xbox360_eq( name, "cross" ) || xbox360_eq( name, "a" ) ) return p->a;
    if ( xbox360_eq( name, "circle" ) || xbox360_eq( name, "b" ) ) return p->b;
    if ( xbox360_eq( name, "square" ) || xbox360_eq( name, "x" ) ) return p->x;
    if ( xbox360_eq( name, "triangle" ) || xbox360_eq( name, "y" ) ) return p->y;
    if ( xbox360_eq( name, "l1" ) ) return p->lb;
    if ( xbox360_eq( name, "r1" ) ) return p->rb;
    if ( xbox360_eq( name, "l2" ) ) return p->lt > 127;
    if ( xbox360_eq( name, "r2" ) ) return p->rt > 127;
    if ( xbox360_eq( name, "options" ) ) return p->start;
    if ( xbox360_eq( name, "touch" ) ) return p->back;
    if ( xbox360_eq( name, "up" ) ) return p->up;
    if ( xbox360_eq( name, "down" ) ) return p->down;
    if ( xbox360_eq( name, "left" ) ) return p->left;
    if ( xbox360_eq( name, "right" ) ) return p->right;
    if ( xbox360_eq( name, "logo" ) ) return p->logo;
    if ( xbox360_eq( name, "l3" ) ) return p->s1_z;
    if ( xbox360_eq( name, "r3" ) ) return p->s2_z;
    if ( xbox360_eq( name, "dpad" ) ) return p->left || p->right || p->up || p->down;
    if ( xbox360_eq( name, "shoulder" ) ) return p->lt || p->rt;
    return 0;
}

void libjoy_xbox360_pump( void )
{
    int i;
    key2joy_load_platform( "xbox360" );
    usb_do_poll();
    for ( i = 0; i < XBOX360_PADS; i++ )
    {
        memset( &xbox360_pad[i], 0, sizeof( xbox360_pad[i] ) );
        xbox360_connected[i] = get_controller_data( &xbox360_pad[i], i ) != 0;
    }
}

void libjoy_xbox360_module_initialize( void )
{
    libjoy_xbox360_pump();
}

void libjoy_xbox360_module_finalize( void )
{
    memset( xbox360_connected, 0, sizeof( xbox360_connected ) );
}

int libjoy_xbox360_num( void )
{
    int i;
    for ( i = XBOX360_PADS - 1; i >= 0; i-- )
        if ( xbox360_connected[i] ) return i + 1;
    return 0;
}

const char * libjoy_xbox360_name( int joy )
{
    return xbox360_valid( joy ) ? "Xbox 360 Controller" : "";
}

int libjoy_xbox360_buttons( int joy )
{
    if ( !xbox360_valid( joy ) || !key2joy_joy_defined( joy ) ) return 0;
    return key2joy_joy_buttons( joy );
}

int libjoy_xbox360_axes( int joy )
{
    if ( !xbox360_valid( joy ) || !key2joy_joy_defined( joy ) ) return 0;
    return key2joy_joy_axes( joy );
}

int libjoy_xbox360_hats( int joy )
{
    return xbox360_valid( joy ) ? 1 : 0;
}

int libjoy_xbox360_get_button( int joy, int button )
{
    const struct controller_data_s * p;
    if ( !xbox360_valid( joy ) || !key2joy_joy_defined( joy ) ) return 0;
    p = &xbox360_pad[joy];
    return xbox360_named( p, key2joy_joy_button( joy, button ) );
}

static int xbox360_axis_named( const struct controller_data_s * p, const char * name )
{
    if ( xbox360_eq( name, "lstick.x" ) ) return p->s1_x;
    if ( xbox360_eq( name, "lstick.y" ) ) return -p->s1_y;
    if ( xbox360_eq( name, "rstick.x" ) ) return p->s2_x;
    if ( xbox360_eq( name, "rstick.y" ) ) return -p->s2_y;
    if ( xbox360_eq( name, "l2" ) ) return ( ( int )p->lt * 257 ) - 32768;
    if ( xbox360_eq( name, "r2" ) ) return ( ( int )p->rt * 257 ) - 32768;
    return 0;
}

int libjoy_xbox360_get_position( int joy, int axis )
{
    if ( !xbox360_valid( joy ) || !key2joy_joy_defined( joy ) ) return 0;
    return xbox360_axis_named( &xbox360_pad[joy], key2joy_joy_axis( joy, axis ) );
}

int libjoy_xbox360_get_hat( int joy, int hat )
{
    const struct controller_data_s * p;
    int value = SDL_HAT_CENTERED;
    if ( !xbox360_valid( joy ) || hat != 0 ) return value;
    p = &xbox360_pad[joy];
    if ( p->up ) value |= SDL_HAT_UP;
    if ( p->down ) value |= SDL_HAT_DOWN;
    if ( p->left ) value |= SDL_HAT_LEFT;
    if ( p->right ) value |= SDL_HAT_RIGHT;
    return value;
}

int libjoy_xbox360_get_accel( int joy, int * x, int * y, int * z )
{
    ( void )joy;
    ( void )x;
    ( void )y;
    ( void )z;
    return -1;
}
