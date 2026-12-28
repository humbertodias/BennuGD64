/*
 * Map Wii pads onto the keyboard SoRR (PC port) waits on at BOMBER_LOGO:
 * Enter / Space / arrows. Compiled only into the wii-powerpc build.
 */

#include <string.h>

#include <ogc/pad.h>
#include <wiiuse/wpad.h>

#include <SDL3/SDL.h>

#include "key2joy.h"
#include "libkey_wii.h"

extern const bool * keystate;

static bool wii_keystate[ SDL_SCANCODE_COUNT ];

static void press( const char * name )
{
    key2joy_press( name, wii_keystate );
}

void libkey_wii_after_events( void )
{
    const bool * sdl;
    int n = 0, copy, i;
    u32 w;
    u16 g;

    sdl = SDL_GetKeyboardState( &n );
    copy = n;
    if ( copy > SDL_SCANCODE_COUNT )
        copy = SDL_SCANCODE_COUNT;
    memset( wii_keystate, 0, sizeof( wii_keystate ) );
    if ( sdl && copy > 0 )
        memcpy( wii_keystate, sdl, ( size_t ) copy * sizeof( bool ) );

    key2joy_load_platform( "wii" );
    WPAD_ScanPads();
    PAD_ScanPads();

    for ( i = 0; i < 4; i++ )
    {
        w = WPAD_ButtonsHeld( i );
        g = PAD_ButtonsHeld( i );

        if ( w & WPAD_BUTTON_A ) press( "wii.a" );
        if ( w & WPAD_BUTTON_PLUS ) press( "wii.plus" );
        if ( w & WPAD_BUTTON_2 ) press( "wii.2" );
        if ( w & WPAD_CLASSIC_BUTTON_A ) press( "classic.a" );
        if ( w & WPAD_CLASSIC_BUTTON_PLUS ) press( "classic.plus" );
        if ( g & PAD_BUTTON_A ) press( "gc.a" );
        if ( g & PAD_BUTTON_START ) press( "gc.start" );

        if ( w & WPAD_BUTTON_B ) press( "wii.b" );
        if ( w & WPAD_BUTTON_HOME ) press( "wii.home" );
        if ( w & WPAD_CLASSIC_BUTTON_B ) press( "classic.b" );
        if ( g & PAD_BUTTON_B ) press( "gc.b" );

        if ( w & WPAD_BUTTON_UP ) press( "wii.up" );
        if ( w & WPAD_CLASSIC_BUTTON_UP ) press( "classic.up" );
        if ( g & PAD_BUTTON_UP ) press( "gc.up" );
        if ( w & WPAD_BUTTON_DOWN ) press( "wii.down" );
        if ( w & WPAD_CLASSIC_BUTTON_DOWN ) press( "classic.down" );
        if ( g & PAD_BUTTON_DOWN ) press( "gc.down" );
        if ( w & WPAD_BUTTON_LEFT ) press( "wii.left" );
        if ( w & WPAD_CLASSIC_BUTTON_LEFT ) press( "classic.left" );
        if ( g & PAD_BUTTON_LEFT ) press( "gc.left" );
        if ( w & WPAD_BUTTON_RIGHT ) press( "wii.right" );
        if ( w & WPAD_CLASSIC_BUTTON_RIGHT ) press( "classic.right" );
        if ( g & PAD_BUTTON_RIGHT ) press( "gc.right" );
    }

    keystate = wii_keystate;
}
