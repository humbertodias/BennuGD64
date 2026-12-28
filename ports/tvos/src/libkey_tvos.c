/*
 * Apple tvOS Siri Remote / Game Controller → keyboard.
 * Compiled only into the tvos-arm64 build.
 *
 *   D-pad / touch     → arrows
 *   Select / A / click → Space
 *   Play/Pause / Start → Enter
 *   Menu / B / Back    → Escape
 * Phantom SDL Escape is cleared (hello.prg would exit with no key pressed).
 *
 * OS_LINUX in misc_tvos.c makes SoRR use joy 0 as P1.
 */

#include <string.h>

#include <SDL3/SDL.h>

#include "key2joy.h"
#include "libkey_tvos.h"

extern const bool * keystate;

static bool tvos_keystate[ SDL_SCANCODE_COUNT ];

static void tvos_press( const char * name )
{
    key2joy_press( name, tvos_keystate );
}

static void tvos_apply_pad( SDL_Gamepad * pad )
{
    if ( SDL_GetGamepadButton( pad, SDL_GAMEPAD_BUTTON_DPAD_UP ) )
        tvos_press( "up" );
    if ( SDL_GetGamepadButton( pad, SDL_GAMEPAD_BUTTON_DPAD_DOWN ) )
        tvos_press( "down" );
    if ( SDL_GetGamepadButton( pad, SDL_GAMEPAD_BUTTON_DPAD_LEFT ) )
        tvos_press( "left" );
    if ( SDL_GetGamepadButton( pad, SDL_GAMEPAD_BUTTON_DPAD_RIGHT ) )
        tvos_press( "right" );
    if ( SDL_GetGamepadButton( pad, SDL_GAMEPAD_BUTTON_SOUTH ) )
        tvos_press( "cross" );
    if ( SDL_GetGamepadButton( pad, SDL_GAMEPAD_BUTTON_START ) )
        tvos_press( "options" );
    if ( SDL_GetGamepadButton( pad, SDL_GAMEPAD_BUTTON_EAST ) ||
         SDL_GetGamepadButton( pad, SDL_GAMEPAD_BUTTON_BACK ) ||
         SDL_GetGamepadButton( pad, SDL_GAMEPAD_BUTTON_GUIDE ) )
        tvos_press( "circle" );
}

void libkey_tvos_after_init( SDL_Window * window )
{
    ( void ) window;
    if ( !SDL_WasInit( SDL_INIT_GAMEPAD ) )
        SDL_InitSubSystem( SDL_INIT_GAMEPAD );
    libkey_tvos_after_events();
}

void libkey_tvos_after_events( void )
{
    const bool * sdl;
    int n = 0, copy;
    SDL_Gamepad * pad;

    sdl = SDL_GetKeyboardState( &n );
    copy = n;
    if ( copy > SDL_SCANCODE_COUNT )
        copy = SDL_SCANCODE_COUNT;
    memset( tvos_keystate, 0, sizeof( tvos_keystate ) );
    if ( sdl && copy > 0 )
        memcpy( tvos_keystate, sdl, ( size_t ) copy * sizeof( bool ) );

    tvos_keystate[ SDL_SCANCODE_ESCAPE ] = false;

    key2joy_load_platform( "tvos" );
    {
        SDL_JoystickID * ids;
        int count = 0, i;
        ids = SDL_GetGamepads( &count );
        if ( ids )
        {
            for ( i = 0; i < count; i++ )
            {
                pad = SDL_GetGamepadFromID( ids[ i ] );
                if ( !pad )
                    pad = SDL_OpenGamepad( ids[ i ] );
                if ( pad )
                    tvos_apply_pad( pad );
            }
            SDL_free( ids );
        }
    }

    keystate = tvos_keystate;
}
