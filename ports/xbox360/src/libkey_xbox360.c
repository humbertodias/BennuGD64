#include <string.h>

#include <input/input.h>
#include <usb/usbmain.h>

#include "key2joy.h"
#include "libkey_xbox360.h"

extern const bool * keystate;

static bool xbox360_keys[SDL_SCANCODE_COUNT];

static void xbox360_press( const char * name )
{
    key2joy_press( name, xbox360_keys );
}

static void xbox360_apply( const struct controller_data_s * pad )
{
    if ( pad->up || pad->s1_y > 16384 ) xbox360_press( "up" );
    if ( pad->down || pad->s1_y < -16384 ) xbox360_press( "down" );
    if ( pad->left || pad->s1_x < -16384 ) xbox360_press( "left" );
    if ( pad->right || pad->s1_x > 16384 ) xbox360_press( "right" );
    if ( pad->a ) xbox360_press( "cross" );
    if ( pad->rb ) xbox360_press( "r1" );
    if ( pad->b ) xbox360_press( "circle" );
    if ( pad->rt > 127 ) xbox360_press( "r2" );
    if ( pad->x ) xbox360_press( "square" );
    if ( pad->lb ) xbox360_press( "l1" );
    if ( pad->y ) xbox360_press( "triangle" );
    if ( pad->lt > 127 ) xbox360_press( "l2" );
    if ( pad->start ) xbox360_press( "options" );
    if ( pad->back ) xbox360_press( "touch" );
}

void libkey_xbox360_after_events( void )
{
    int i;

    key2joy_load_platform( "xbox360" );
    memset( xbox360_keys, 0, sizeof( xbox360_keys ) );
    usb_do_poll();
    for ( i = 0; i < 4; i++ )
    {
        struct controller_data_s pad;
        memset( &pad, 0, sizeof( pad ) );
        if ( get_controller_data( &pad, i ) )
            xbox360_apply( &pad );
    }
    keystate = xbox360_keys;
}

void libkey_xbox360_after_init( SDL_Window * window )
{
    ( void )window;
    libkey_xbox360_after_events();
}
