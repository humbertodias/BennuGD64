#include "debugger/mode.h"
/*
 *  Copyright © 2006-2013 SplinterGU (Fenix/Bennugd)
 *  Copyright © 2002-2006 Fenix Team (Fenix)
 *  Copyright © 1999-2002 José Luis Cebrián Pagüe (Fenix)
 *
 *  This file is part of Bennu - Game Development
 *
 *  This software is provided 'as-is', without any express or implied
 *  warranty. In no event will the authors be held liable for any damages
 *  arising from the use of this software.
 *
 *  Permission is granted to anyone to use this software for any purpose,
 *  including commercial applications, and to alter it and redistribute it
 *  freely, subject to the following restrictions:
 *
 *     1. The origin of this software must not be misrepresented; you must not
 *     claim that you wrote the original software. If you use this software
 *     in a product, an acknowledgment in the product documentation would be
 *     appreciated but is not required.
 *
 *     2. Altered source versions must be plainly marked as such, and must not be
 *     misrepresented as being the original software.
 *
 *     3. This notice may not be removed or altered from any source
 *     distribution.
 *
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bgddl.h"
#include "bgdrtm.h"
#include "xstrings.h"

#include "libgrbase.h"
#include "libvideo.h"

#include <SDL3/SDL.h>
#include "sdl3_compat.h"

/* --------------------------------------------------------------------------- */
/* Window Manager                                                              */
/* --------------------------------------------------------------------------- */

/**
 * @brief Sets the title of the window. Builds with a version string show it after the title, as "title | version".
 * @param title Title
 * @return 1
 */
static int bgd_set_title( INSTANCE * my, intptr_t * params )
{
    gr_set_caption( ( char * )string_get( params[0] ) ) ;
    return 1 ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Sets the icon of the window from a map. Its top-left 32x32 pixels are used, or the whole map if it is smaller, with color 0 transparent.
 * @param file Library of the map; 0 for the system library
 * @param graph Code of the map; a map that does not exist leaves the window icon unchanged
 * @return 1
 */
static int bgd_set_icon( INSTANCE * my, intptr_t * params )
{
    gr_set_icon( bitmap_get( params[0], params[1] ) );
    return 1 ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Minimizes the window.
 * @return 1, or 0 if there is no window
 */
static int bgd_minimize( INSTANCE * my, intptr_t * params )
{
    if ( !window ) return 0;
    SDL_MinimizeWindow( window );
    return 1;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Moves the window on the desktop.
 * @param x Horizontal position of the top-left corner on the desktop
 * @param y Vertical position of the top-left corner on the desktop
 * @return 1, or 0 in full screen or if there is no window
 */
static int bgd_move_window( INSTANCE * my, intptr_t * params )
{
    if ( full_screen || !window ) return 0;
    SDL_SetWindowPosition( window, params[0], params[1] );
    return 1;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Reads the position of the window on the desktop.
 * @param x Variable that receives the horizontal position of the top-left corner; may be NULL
 * @param y Variable that receives the vertical position of the top-left corner; may be NULL
 * @return 1, or -1 in full screen or if there is no window
 */
static int bgd_get_window_pos( INSTANCE * my, intptr_t * params )
{
    int x, y;

    if ( full_screen || !window ) return -1;

    SDL_GetWindowPosition( window, &x, &y );
    if ( params[0] ) { *(( int * )( params[0] ) ) = x; BGD_TRACE(editor_native_move()); }
    if ( params[1] ) { *(( int * )( params[1] ) ) = y; BGD_TRACE(editor_native_move()); }
    return 1 ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Reads the size of the window. Both pairs receive the same size.
 * @param window_width Variable that receives the width, in screen coordinates; may be NULL
 * @param window_height Variable that receives the height, in screen coordinates; may be NULL
 * @param client_width Variable that receives the width, in screen coordinates; may be NULL
 * @param client_height Variable that receives the height, in screen coordinates; may be NULL
 * @return 1, or -1 if there is no window
 */
static int bgd_get_window_size( INSTANCE * my, intptr_t * params )
{
    int w, h;

    if ( !window ) return -1;

    SDL_GetWindowSize( window, &w, &h );
    if ( params[0] ) { *(( int * )( params[0] ) ) = w; BGD_TRACE(editor_native_move()); }
    if ( params[1] ) { *(( int * )( params[1] ) ) = h; BGD_TRACE(editor_native_move()); }
    if ( params[2] ) { *(( int * )( params[2] ) ) = w; BGD_TRACE(editor_native_move()); }
    if ( params[3] ) { *(( int * )( params[3] ) ) = h; BGD_TRACE(editor_native_move()); }
    return 1 ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Reads the desktop size of the display that shows the window, or of the main display.
 * @param width Variable that receives the width, in screen coordinates; may be NULL
 * @param height Variable that receives the height, in screen coordinates; may be NULL
 * @return 1, or -1 if the display mode could not be read
 */
static int bgd_get_desktop_size( INSTANCE * my, intptr_t * params )
{
    const SDL_DisplayMode * mode;
    SDL_DisplayID display_id = 0;

    if ( window ) display_id = SDL_GetDisplayForWindow( window );
    if ( !display_id ) display_id = SDL_GetPrimaryDisplay();

    mode = SDL_GetDesktopDisplayMode( display_id );
    if ( !mode ) return -1;

    if ( params[0] ) { *(( int * )( params[0] ) ) = mode->w; BGD_TRACE(editor_native_move()); }
    if ( params[1] ) { *(( int * )( params[1] ) ) = mode->h; BGD_TRACE(editor_native_move()); }
    return 1 ;
}

/* --------------------------------------------------------------------------- */
/* exports                                                                     */
/* --------------------------------------------------------------------------- */

#include "mod_wm_exports.h"

/* --------------------------------------------------------------------------- */
