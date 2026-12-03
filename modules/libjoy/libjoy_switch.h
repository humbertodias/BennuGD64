#ifndef __LIBJOY_SWITCH_H
#define __LIBJOY_SWITCH_H

#include <SDL3/SDL.h>

#include "libjoy_internal.h"

static inline int libjoy_switch_name_eq( const char * a, const char * b )
{
    if ( !a || !b )
        return 0;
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

/* devkitPro SDL default map (handheld / Pro / paired Joy-Cons). */
static inline int libjoy_switch_sdl_button( const char * name )
{
    static const struct { const char * name; int button; } table[] = {
        { "circle", 0 },
        { "cross", 1 },
        { "triangle", 2 },
        { "square", 3 },
        { "l3", 4 },
        { "r3", 5 },
        { "l1", 6 },
        { "r1", 7 },
        { "l2", 8 },
        { "r2", 9 },
        { "options", 10 },
        { "touch", 11 },
        { "left", 12 },
        { "up", 13 },
        { "right", 14 },
        { "down", 15 }
    };
    int i;

    if ( !name )
        return -1;
    for ( i = 0; i < ( int )( sizeof( table ) / sizeof( table[ 0 ] ) ); i++ )
        if ( libjoy_switch_name_eq( name, table[ i ].name ) )
            return table[ i ].button;
    return -1;
}

static inline int libjoy_switch_open( int joy )
{
    return joy >= 0 && joy < _max_joys && joy < MAX_JOYS && _joysticks[ joy ];
}

static inline int libjoy_switch_held( int joy, const char * name )
{
    int button;

    if ( !libjoy_switch_open( joy ) )
        return 0;
    button = libjoy_switch_sdl_button( name );
    if ( button < 0 )
        return 0;
    return SDL_GetJoystickButton( _joysticks[ joy ], button ) ? 1 : 0;
}

static inline int libjoy_switch_axis_value( int joy, int axis )
{
    if ( !libjoy_switch_open( joy ) || axis < 0 )
        return 0;
    return ( int ) SDL_GetJoystickAxis( _joysticks[ joy ], axis );
}

int         libjoy_switch_num( void );
const char *libjoy_switch_name( int joy );
int         libjoy_switch_buttons( int joy );
int         libjoy_switch_axes( int joy );
int         libjoy_switch_hats( int joy );
int         libjoy_switch_get_button( int joy, int button );
int         libjoy_switch_get_position( int joy, int axis );
int         libjoy_switch_get_hat( int joy, int hat );
int         libjoy_switch_get_accel( int joy, int * x, int * y, int * z );
void        libjoy_switch_module_initialize( void );
void        libjoy_switch_module_finalize( void );
void        libjoy_switch_pump( void );

#endif
