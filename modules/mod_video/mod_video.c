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

/* --------------------------------------------------------------------------- */

#include <SDL3/SDL.h>
#include "sdl3_compat.h"

#include <stdlib.h>
#include <stdint.h>

#include "bgdrtm.h"
#include "bgd_lowmem.h"

#include "libgrbase.h"
#include "libvideo.h"
#include "librender.h"

#include "bgddl.h"
#include "dlvaracc.h"

/* --------------------------------------------------------------------------- */

enum {
    GRAPH_MODE = 0
};

/* --------------------------------------------------------------------------- */

DLVARFIXUP __bgdexport( mod_video, globals_fixup )[] =
{
    /* Nombre de variable global, puntero al dato, tamaño del elemento, cantidad de elementos */
    { "graph_mode" , NULL, -1, -1 },
    { NULL , NULL, -1, -1 }
};

/* --------------------------------------------------------------------------- */

/* Funciones de inicialización y carga */

/**
 * @brief Sets the screen resolution, packed in one number. Depth and options come from GRAPH_MODE.
 * @param mode Width * 10000 + height, such as the M640X480 constants; a width or height below 1 becomes 320 or 200
 * @return 0 on success, -1 if the screen or window could not be created
 */
static int modvideo_set_mode( INSTANCE * my, intptr_t * params )
{
    return gr_set_mode( params[0] / 10000, params[0] % 10000, 0 ) ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Sets the screen resolution. Depth and options come from GRAPH_MODE.
 * @param width Width, in pixels; below 1 becomes 320
 * @param height Height, in pixels; below 1 becomes 200
 * @return 0 on success, -1 if the screen or window could not be created
 */
static int modvideo_set_mode_2( INSTANCE * my, intptr_t * params )
{
    return gr_set_mode( params[0], params[1], 0 ) ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Sets the screen resolution and color depth, keeping the options in GRAPH_MODE.
 * @param width Width, in pixels; below 1 becomes 320
 * @param height Height, in pixels; below 1 becomes 200
 * @param depth Bits per pixel: MODE_8BITS, MODE_16BITS or MODE_32BITS
 * @return 0 on success, -1 if the screen or window could not be created
 */
static int modvideo_set_mode_3( INSTANCE * my, intptr_t * params )
{
    GLODWORD( mod_video, GRAPH_MODE ) = (( GLODWORD( mod_video, GRAPH_MODE ) & 0xFF00 ) | params[2] );
    return gr_set_mode( params[0], params[1], 0 ) ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Sets the screen resolution, color depth and options, replacing GRAPH_MODE.
 * @param width Width, in pixels; below 1 becomes 320
 * @param height Height, in pixels; below 1 becomes 200
 * @param depth Bits per pixel: MODE_8BITS, MODE_16BITS or MODE_32BITS
 * @param flags Options, combined with |: MODE_WINDOW, MODE_FULLSCREEN, MODE_2XSCALE, MODE_DOUBLEBUFFER, MODE_HARDWARE, MODE_MODAL (grabs mouse and keyboard), MODE_FRAMELESS and MODE_WAITVSYNC
 * @return 0 on success, -1 if the screen or window could not be created
 */
static int modvideo_set_mode_4( INSTANCE * my, intptr_t * params )
{
    GLODWORD( mod_video, GRAPH_MODE ) = ( params[2] | params[3] );
    return gr_set_mode( params[0], params[1], 0 ) ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Sets the frames per second and the most frames that may be skipped to keep up.
 * @param fps Frames per second; 0 for no limit
 * @param skip Most frames that may be skipped in a row when the program runs late; 0 never skips
 * @return The fps given
 */
static int modvideo_set_fps( INSTANCE * my, intptr_t * params )
{
    gr_set_fps( params[0], params[1] ) ;
    return params[0];
}

/* --------------------------------------------------------------------------- */
/*
The list lives in the low 32-bit address range (bgd_low_malloc), like the
program's own variables, because a language POINTER is 4 bytes on LP64 hosts
and the program reads the list directly (modes[0], modes[1], ...).
*/

/**
 * @brief The full-screen resolutions of the main display.
 * @param depth Ignored
 * @param flags Ignored
 * @return Address of a list of width, height pairs, in pixels, ended by 0, 0; it stays valid until the next call. 0 if there are none, -2 if out of memory
 */
static int modvideo_list_modes( INSTANCE * my, intptr_t * params )
{
    int i, n = 0;
    static int * available_modes = NULL ;
    SDL_DisplayMode ** modes;
    SDL_DisplayID display_id;

    (void)params; /* depth/flags retained for API compatibility */

    display_id = SDL_GetPrimaryDisplay();
    modes = SDL_GetFullscreenDisplayModes( display_id, &n );
    if ( !modes || n <= 0 )
    {
        if ( modes ) SDL_free( modes );
        return 0;
    }

    bgd_low_free( available_modes );
    available_modes = bgd_low_malloc( ( 1 + n ) * sizeof( int ) * 2 );
    if ( !available_modes )
    {
        SDL_free( modes );
        return -2;
    }

    for ( i = 0; i < n; ++i )
    {
        available_modes[i*2  ] = modes[i]->w;
        available_modes[i*2+1] = modes[i]->h;
    }
    available_modes[i*2  ] = 0;
    available_modes[i*2+1] = 0;

    SDL_free( modes );

    return ( int )( intptr_t )available_modes;
}

/* --------------------------------------------------------------------------- */

/*
   returns 0 if the requested mode is not supported under any bit depth,
   or returns the bits-per-pixel of the closest available
   mode with the given width, height and requested flags

   params:
        height,width,depth,flags

*/

/**
 * @brief Checks a resolution against the full-screen modes of the main display. Any resolution is accepted, as it can be used in a window.
 * @param width Width, in pixels
 * @param height Height, in pixels
 * @param depth Bits per pixel; 0 to take it from flags
 * @param flags Options; MODE_32BITS or MODE_16BITS give the depth when depth is 0, otherwise 8
 * @return Bits per pixel of the full-screen mode with that size, or the requested depth if there is none
 */
static int modvideo_mode_is_ok( INSTANCE * my, intptr_t * params )
{
    int depth = params[2];
    int i, n = 0;
    SDL_DisplayMode ** modes;
    SDL_DisplayID display_id;

    if ( !depth ) depth = ( params[3] & MODE_32BITS ) ? 32 : (( params[3] & MODE_16BITS ) ? 16 : 8 );

    display_id = SDL_GetPrimaryDisplay();
    modes = SDL_GetFullscreenDisplayModes( display_id, &n );
    if ( modes )
    {
        for ( i = 0; i < n; ++i )
        {
            if ( modes[i]->w == params[0] && modes[i]->h == params[1] )
            {
                int bpp = SDL_BITSPERPIXEL( modes[i]->format );
                SDL_free( modes );
                return bpp ? bpp : depth;
            }
        }
        SDL_free( modes );
    }

    /* Windowed modes are always acceptable */
    return depth;
}

/* --------------------------------------------------------------------------- */
/* exports                                                                     */
/* --------------------------------------------------------------------------- */

#include "mod_video_exports.h"

/* --------------------------------------------------------------------------- */
