/*
 * PlayStation 5 DualSense → Bennu key(). Compiled only into the ps5-x86_64 build.
 *
 *   D-pad / left stick  → arrows
 *   Cross / R1          → C + Ctrl
 *   Circle / R2         → V + Alt
 *   Square / L1         → X + Space
 *   Triangle / L2       → B
 *   OPTIONS             → Enter
 *   TOUCH PAD           → Escape
 */

#include <string.h>

#include <SDL3/SDL.h>

#include "key2joy.h"
#include "libkey_ps5.h"
#include "ps5_platform.h"

extern const bool * keystate;

#define PS5_ANA_CENTER  0x80
#define PS5_ANA_DEAD    0x40

static bool ps5_keystate[ SDL_SCANCODE_COUNT ];

static int ps5_deadzone( void )
{
    int dead = key2joy_deadzone();
    return dead >= 0 ? dead : PS5_ANA_DEAD;
}

static void press( const char * name )
{
    key2joy_press( name, ps5_keystate );
}

static void apply_pad( const ScePadData * pad )
{
    unsigned ana_x, ana_y;
    uint32_t b;

    if ( !pad )
        return;
    b = pad->buttons;

    if ( b & SCE_PAD_BUTTON_UP )
        press( "up" );
    if ( b & SCE_PAD_BUTTON_DOWN )
        press( "down" );
    if ( b & SCE_PAD_BUTTON_LEFT )
        press( "left" );
    if ( b & SCE_PAD_BUTTON_RIGHT )
        press( "right" );

    ana_x = ( unsigned ) pad->leftStick.x;
    ana_y = ( unsigned ) pad->leftStick.y;
    if ( ana_x < ( unsigned )( PS5_ANA_CENTER - ps5_deadzone() ) )
        press( "lstick.left" );
    if ( ana_x > ( unsigned )( PS5_ANA_CENTER + ps5_deadzone() ) )
        press( "lstick.right" );
    if ( ana_y < ( unsigned )( PS5_ANA_CENTER - ps5_deadzone() ) )
        press( "lstick.up" );
    if ( ana_y > ( unsigned )( PS5_ANA_CENTER + ps5_deadzone() ) )
        press( "lstick.down" );

    if ( b & SCE_PAD_BUTTON_CROSS )
        press( "cross" );
    if ( b & SCE_PAD_BUTTON_R1 )
        press( "r1" );
    if ( b & SCE_PAD_BUTTON_CIRCLE )
        press( "circle" );
    if ( b & SCE_PAD_BUTTON_R2 )
        press( "r2" );
    if ( b & SCE_PAD_BUTTON_SQUARE )
        press( "square" );
    if ( b & SCE_PAD_BUTTON_L1 )
        press( "l1" );
    if ( b & SCE_PAD_BUTTON_TRIANGLE )
        press( "triangle" );
    if ( b & SCE_PAD_BUTTON_L2 )
        press( "l2" );

    if ( b & SCE_PAD_BUTTON_OPTIONS )
        press( "options" );
    if ( b & SCE_PAD_BUTTON_TOUCH_PAD )
        press( "touch" );
}

void libkey_ps5_after_init( SDL_Window * window )
{
    ( void ) window;
    libkey_ps5_after_events();
}

void libkey_ps5_after_events( void )
{
    const bool * sdl;
    int n = 0, copy, i;
    ScePadData pad;

    key2joy_load_platform( "ps5" );

    sdl = SDL_GetKeyboardState( &n );
    copy = n;
    if ( copy > SDL_SCANCODE_COUNT )
        copy = SDL_SCANCODE_COUNT;
    memset( ps5_keystate, 0, sizeof( ps5_keystate ) );
    if ( sdl && copy > 0 )
        memcpy( ps5_keystate, sdl, ( size_t ) copy * sizeof( bool ) );

    ps5_keystate[ SDL_SCANCODE_ESCAPE ] = false;

    for ( i = 0; i < ps5_platform_pad_count(); i++ )
    {
        memset( &pad, 0, sizeof( pad ) );
        if ( ps5_platform_read_pad_index( i, &pad ) == 0 )
            apply_pad( &pad );
    }

    keystate = ps5_keystate;
}
