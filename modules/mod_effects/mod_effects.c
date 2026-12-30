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

#include "bgddl.h"

#include "libgrbase.h"

#include "mod_effects.h"

/* ----------------------------------------------------------------- */

/**
 * @brief Applies a 3x3 convolution filter to a 16 or 32-bit map, keeping alpha.
 * Pixels of value 0 (transparent) are left alone; a transparent neighbor takes the color of the one before it in its row, or black.
 * Results are clamped to 0..255 per channel, and black results become 0 (transparent).
 * @param file Library of the map; 0 for the system library
 * @param graph Code of the map
 * @param kernel Array of 10 ints: 9 weights, row by row from the top left, then the divisor (0 is treated as 1)
 * @return 1, or 0 if the map does not exist, has fewer than 16 bits per pixel or there is not enough memory
 */
static int modeffects_filter( INSTANCE *my, intptr_t *params )
{
    return gr_effect_filter( bitmap_get( params[0], params[1] ), ( int * )params[2] );
}

/**
 * @brief Blurs a 16 or 32-bit map, keeping alpha. Pixels of value 0 (transparent) are left alone, but count as black neighbors.
 * @param file Library of the map; 0 for the system library
 * @param graph Code of the map
 * @param method BLUR_NORMAL (average with the left and upper pixels), BLUR_3X3 (3x3 average), BLUR_5X5 (5x5 average) or BLUR_5X5_MAP (5x5 average read from a copy, so blurred pixels do not feed into the next ones); other values do nothing
 * @return 1, or 0 if the map does not exist or has fewer than 16 bits per pixel
 */
static int modeffects_blur( INSTANCE *my, intptr_t *params )
{
    return gr_effect_blur( bitmap_get( params[0], params[1] ), params[2] );
}

/**
 * @brief Turns the colors of a 16 or 32-bit map into shades of gray, or of a color, keeping alpha.
 * The shade is 0.3 red + 0.59 green + 0.11 blue. Black pixels are left alone.
 * @param file Library of the map; 0 for the system library
 * @param graph Code of the map
 * @param method Channels that get the shade: GSCALE_RGB (gray), GSCALE_R, GSCALE_G, GSCALE_B, GSCALE_RG, GSCALE_RB or GSCALE_GB; GSCALE_OFF or any other value keeps the colors
 * @return 1, or 0 if the map does not exist or has fewer than 16 bits per pixel
 */
static int modeffects_grayscale( INSTANCE *my, intptr_t *params )
{
    return gr_effect_grayscale( bitmap_get( params[0], params[1] ), params[2] );
}

/**
 * @brief Turns the colors of a 16 or 32-bit map into shades of one color, keeping alpha.
 * Each channel gets the gray shade (0.3 red + 0.59 green + 0.11 blue) times its factor. Black pixels are left alone.
 * @param file Library of the map; 0 for the system library
 * @param graph Code of the map
 * @param r Factor for red, 0 to 1; results above 255 are not clamped
 * @param g Factor for green, 0 to 1; results above 255 are not clamped
 * @param b Factor for blue, 0 to 1; results above 255 are not clamped
 * @return 1, or 0 if the map does not exist or has fewer than 16 bits per pixel
 */
static int modeffects_rgbscale( INSTANCE *my, intptr_t *params )
{
    return gr_effect_rgbscale( bitmap_get( params[0], params[1] ),
                               bgd_param_float( params[2] ), bgd_param_float( params[3] ), bgd_param_float( params[4] ) );
}

/* ----------------------------------------------------------------- */
/* exports                                                           */
/* ----------------------------------------------------------------- */

#include "mod_effects_exports.h"

/* ----------------------------------------------------------------- */
