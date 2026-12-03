/*
 * Nintendo Switch pad → key(), from key2joy.cfg.
 * Same face-position names as the PlayStation maps (cross is the bottom button).
 */

#include <string.h>

#include <SDL3/SDL.h>

#include "key2joy.h"
#include "libjoy_switch.h"
#include "libkey_switch.h"

extern const bool * keystate;

static bool switch_keystate[ SDL_SCANCODE_COUNT ];

static int switch_deadzone( void )
{
    int dead = key2joy_deadzone();
    if ( dead < 0 )
        dead = 64;
    return dead * 256;
}

static void press( const char * name )
{
    key2joy_press( name, switch_keystate );
}

static void apply_pad( int joy )
{
    int dead = switch_deadzone();
    int x = libjoy_switch_axis_value( joy, 0 );
    int y = libjoy_switch_axis_value( joy, 1 );

    if ( libjoy_switch_held( joy, "up" ) )
        press( "up" );
    if ( libjoy_switch_held( joy, "down" ) )
        press( "down" );
    if ( libjoy_switch_held( joy, "left" ) )
        press( "left" );
    if ( libjoy_switch_held( joy, "right" ) )
        press( "right" );

    if ( x < -dead )
        press( "lstick.left" );
    if ( x > dead )
        press( "lstick.right" );
    if ( y < -dead )
        press( "lstick.up" );
    if ( y > dead )
        press( "lstick.down" );

    if ( libjoy_switch_held( joy, "cross" ) )
        press( "cross" );
    if ( libjoy_switch_held( joy, "r1" ) )
        press( "r1" );
    if ( libjoy_switch_held( joy, "circle" ) )
        press( "circle" );
    if ( libjoy_switch_held( joy, "r2" ) )
        press( "r2" );
    if ( libjoy_switch_held( joy, "square" ) )
        press( "square" );
    if ( libjoy_switch_held( joy, "l1" ) )
        press( "l1" );
    if ( libjoy_switch_held( joy, "triangle" ) )
        press( "triangle" );
    if ( libjoy_switch_held( joy, "l2" ) )
        press( "l2" );
    if ( libjoy_switch_held( joy, "options" ) )
        press( "options" );
    if ( libjoy_switch_held( joy, "touch" ) )
        press( "touch" );
}

void libkey_switch_after_init( SDL_Window * window )
{
    ( void ) window;
    libkey_switch_after_events();
}

void libkey_switch_after_events( void )
{
    const bool * sdl;
    int n = 0, copy, i, pads;

    key2joy_load_platform( "switch" );
    if ( SDL_WasInit( SDL_INIT_JOYSTICK ) )
        SDL_UpdateJoysticks();

    sdl = SDL_GetKeyboardState( &n );
    copy = n;
    if ( copy > SDL_SCANCODE_COUNT )
        copy = SDL_SCANCODE_COUNT;
    memset( switch_keystate, 0, sizeof( switch_keystate ) );
    if ( sdl && copy > 0 )
        memcpy( switch_keystate, sdl, ( size_t ) copy * sizeof( bool ) );

    pads = libjoy_switch_num();
    for ( i = 0; i < pads; i++ )
        apply_pad( i );

    keystate = switch_keystate;
}
