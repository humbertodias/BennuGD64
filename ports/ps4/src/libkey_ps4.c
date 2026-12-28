/*
 * PlayStation 4 DualShock → Bennu key(). Compiled only into the ps4-x86_64 build.
 *
 * key() and JOY_* follow key2joy.cfg. There is no compiled pad map.
 */

#include <string.h>

#include <orbis/Pad.h>
#include <orbis/UserService.h>
#include <SDL3/SDL.h>

#include "key2joy.h"
#include "libkey_ps4.h"
#include "ps4_platform.h"

extern const bool * keystate;

#define PS4_ANA_CENTER  0x80
#define PS4_ANA_DEAD    0x40

static bool ps4_keystate[ SDL_SCANCODE_COUNT ];

static int ps4_deadzone( void )
{
    int dead = key2joy_deadzone();
    return dead >= 0 ? dead : PS4_ANA_DEAD;
}

static void press( const char * name )
{
    key2joy_press( name, ps4_keystate );
}

static void apply_pad( const OrbisPadData * pad )
{
    unsigned ana_x, ana_y;
    uint32_t b;

    if ( !pad )
        return;
    b = pad->buttons;

    if ( b & ORBIS_PAD_BUTTON_UP )
        press( "up" );
    if ( b & ORBIS_PAD_BUTTON_DOWN )
        press( "down" );
    if ( b & ORBIS_PAD_BUTTON_LEFT )
        press( "left" );
    if ( b & ORBIS_PAD_BUTTON_RIGHT )
        press( "right" );

    ana_x = ( unsigned ) pad->leftStick.x;
    ana_y = ( unsigned ) pad->leftStick.y;
    if ( ana_x < ( unsigned )( PS4_ANA_CENTER - ps4_deadzone() ) )
        press( "lstick.left" );
    if ( ana_x > ( unsigned )( PS4_ANA_CENTER + ps4_deadzone() ) )
        press( "lstick.right" );
    if ( ana_y < ( unsigned )( PS4_ANA_CENTER - ps4_deadzone() ) )
        press( "lstick.up" );
    if ( ana_y > ( unsigned )( PS4_ANA_CENTER + ps4_deadzone() ) )
        press( "lstick.down" );

    if ( b & ORBIS_PAD_BUTTON_CROSS )
        press( "cross" );
    if ( b & ORBIS_PAD_BUTTON_R1 )
        press( "r1" );
    if ( b & ORBIS_PAD_BUTTON_CIRCLE )
        press( "circle" );
    if ( b & ORBIS_PAD_BUTTON_R2 )
        press( "r2" );
    if ( b & ORBIS_PAD_BUTTON_SQUARE )
        press( "square" );
    if ( b & ORBIS_PAD_BUTTON_L1 )
        press( "l1" );
    if ( b & ORBIS_PAD_BUTTON_TRIANGLE )
        press( "triangle" );
    if ( b & ORBIS_PAD_BUTTON_L2 )
        press( "l2" );

    if ( b & ORBIS_PAD_BUTTON_OPTIONS )
        press( "options" );
    if ( b & ORBIS_PAD_BUTTON_TOUCH_PAD )
        press( "touch" );
}

void libkey_ps4_after_init( SDL_Window * window )
{
    ( void ) window;
    /* Open the pads here too: a game may import mod_key without mod_joy.
       ps4_platform_initialize() runs only once. */
    ps4_platform_initialize();
    libkey_ps4_after_events();
}

void libkey_ps4_after_events( void )
{
    const bool * sdl;
    int n = 0, copy, i;
    OrbisPadData pad;

    key2joy_load_platform( "ps4" );

    sdl = SDL_GetKeyboardState( &n );
    copy = n;
    if ( copy > SDL_SCANCODE_COUNT )
        copy = SDL_SCANCODE_COUNT;
    memset( ps4_keystate, 0, sizeof( ps4_keystate ) );
    if ( sdl && copy > 0 )
        memcpy( ps4_keystate, sdl, ( size_t ) copy * sizeof( bool ) );

    ps4_keystate[ SDL_SCANCODE_ESCAPE ] = false;

    for ( i = 0; i < ps4_platform_pad_count(); i++ )
    {
        memset( &pad, 0, sizeof( pad ) );
        if ( ps4_platform_read_pad_index( i, &pad ) == 0 )
            apply_pad( &pad );
    }

    keystate = ps4_keystate;
}
