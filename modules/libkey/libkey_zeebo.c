/*
 * Same pad, as keys. SoRR on an OS it does not know reads the keyboard,
 * and the Zeebo port reports OS_ZEEBO. The map is the Xbox one's, which
 * is SoRR's default: arrows, C/Ctrl, V/Alt, X/Space, Enter.
 */

#include <string.h>

#include <SDL3/SDL.h>

#include "key2joy.h"
#include "libjoy_zeebo.h"
#include "libkey_zeebo.h"

extern const bool * keystate;

static bool zeebo_keys[SDL_SCANCODE_COUNT];

static void zeebo_press( const char * name )
{
    key2joy_press( name, zeebo_keys );
}

void libkey_zeebo_after_events( void )
{
    key2joy_load_platform( "zeebo" );
    memset( zeebo_keys, 0, sizeof( zeebo_keys ) );
    libjoy_zeebo_pump();

    if ( libjoy_zeebo_get_hat( 0, 0 ) & SDL_HAT_UP ||
         libjoy_zeebo_get_position( 0, 1 ) < -16384 )
        zeebo_press( "up" );
    if ( libjoy_zeebo_get_hat( 0, 0 ) & SDL_HAT_DOWN ||
         libjoy_zeebo_get_position( 0, 1 ) > 16384 )
        zeebo_press( "down" );
    if ( libjoy_zeebo_get_hat( 0, 0 ) & SDL_HAT_LEFT ||
         libjoy_zeebo_get_position( 0, 0 ) < -16384 )
        zeebo_press( "left" );
    if ( libjoy_zeebo_get_hat( 0, 0 ) & SDL_HAT_RIGHT ||
         libjoy_zeebo_get_position( 0, 0 ) > 16384 )
        zeebo_press( "right" );

    if ( libjoy_zeebo_get_button( 0, 0 ) )
        zeebo_press( "cross" );
    if ( libjoy_zeebo_get_button( 0, 1 ) )
        zeebo_press( "circle" );
    if ( libjoy_zeebo_get_button( 0, 2 ) )
        zeebo_press( "square" );
    if ( libjoy_zeebo_get_button( 0, 3 ) )
        zeebo_press( "triangle" );
    if ( libjoy_zeebo_get_button( 0, 5 ) )
        zeebo_press( "r1" );
    if ( libjoy_zeebo_get_button( 0, 8 ) || libjoy_zeebo_get_button( 0, 9 ) )
        zeebo_press( "options" );

    keystate = zeebo_keys;
}

void libkey_zeebo_after_init( SDL_Window * window )
{
    ( void )window;
    libkey_zeebo_after_events();
}
