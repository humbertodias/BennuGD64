#include <string.h>

#include <SDL3/SDL.h>
#include "key2joy.h"
#include "libjoy_xbox.h"
#include "libkey_xbox.h"

extern const bool * keystate;

static bool xbox_keys[SDL_SCANCODE_COUNT];

static void xbox_press( const char * name )
{
    key2joy_press( name, xbox_keys );
}

static void xbox_apply( int joy );

void libkey_xbox_after_events( void )
{
    int joy, n;

    key2joy_load_platform( "xbox" );
    memset( xbox_keys, 0, sizeof( xbox_keys ) );
    libjoy_xbox_pump();
    n = libjoy_xbox_num();
    for ( joy = 0; joy < n; joy++ )
        xbox_apply( joy );
    keystate = xbox_keys;
}

static void xbox_apply( int joy )
{
    int up = libjoy_xbox_held( joy, "up" ) || libjoy_xbox_get_position( joy, 1 ) < -16384;
    int down = libjoy_xbox_held( joy, "down" ) || libjoy_xbox_get_position( joy, 1 ) > 16384;
    int left = libjoy_xbox_held( joy, "left" ) || libjoy_xbox_get_position( joy, 0 ) < -16384;
    int right = libjoy_xbox_held( joy, "right" ) || libjoy_xbox_get_position( joy, 0 ) > 16384;

    if ( up ) xbox_press( "up" );
    if ( down ) xbox_press( "down" );
    if ( left ) xbox_press( "left" );
    if ( right ) xbox_press( "right" );
    if ( libjoy_xbox_held( joy, "cross" ) )
        xbox_press( "cross" );
    if ( libjoy_xbox_held( joy, "circle" ) )
        xbox_press( "circle" );
    if ( libjoy_xbox_held( joy, "square" ) )
        xbox_press( "square" );
    if ( libjoy_xbox_held( joy, "triangle" ) )
        xbox_press( "triangle" );
    if ( libjoy_xbox_held( joy, "r2" ) )
        xbox_press( "r2" );
    if ( libjoy_xbox_held( joy, "options" ) )
        xbox_press( "options" );
    if ( libjoy_xbox_held( joy, "touch" ) )
        xbox_press( "touch" );
}

void libkey_xbox_after_init( SDL_Window * window )
{
    ( void )window;
    libkey_xbox_after_events();
}
