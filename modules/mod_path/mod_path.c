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

/* The mod_path module over the path finding in bgdcore
   (core/bgdcore/src/gfx/g_path.c). */

#include "bgddl.h"

#include "libgrbase.h"

#include "mod_path.h"

/* --------------------------------------------------------------------------- */
/* Funciones de búsqueda de caminos */

/**
 * @brief Finds a path between two points of an 8-bit map, where pixels with
 * a value at or above the PATH_WALL threshold are walls. Read the points with
 * PATH_GETXY.
 *
 * Pixel values below the threshold are passable; the search favors lower
 * values. Points whose squared distance to the destination exceeds 131072
 * (about 362 pixels) are never used, so farther starts find no path. Points
 * outside the map are never used either, so a destination outside it finds
 * no path.
 * @param file File identifier of the map (0 for the system file)
 * @param graph Graphic identifier of the map
 * @param x_start Horizontal position of the start, in pixels
 * @param y_start Vertical position of the start, in pixels
 * @param x_end Horizontal position of the destination, in pixels
 * @param y_end Vertical position of the destination, in pixels
 * @param options 0, or a sum of PF_NODIAG (no diagonal moves) and PF_REVERSE
 * (points from the destination to the start)
 * @return 1 if a path was found, 0 if not or if the map doesn't exist or
 * isn't 8-bit
 */
static int modpathfind_path_find( INSTANCE * my, intptr_t * params )
{
    GRAPH * gpath = bitmap_get( params[0], params[1] ) ;
    if ( !gpath || !gpath->format || gpath->format->depth != 8 ) return 0;
    return gr_path_find( gpath, params[2], params[3], params[4], params[5], params[6] ) ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Reads the next point of the path found by the last PATH_FIND call,
 * from the start (included) to the destination, or the other way with
 * PF_REVERSE.
 * @param x Variable that receives the horizontal position, in pixels
 * @param y Variable that receives the vertical position, in pixels
 * @return 1 if a point was read, 0 when there are no more (the variables are
 * left unchanged)
 */
static int modpathfind_path_getxy( INSTANCE * my, intptr_t * params )
{
    return gr_path_get(( int * )params[0], ( int * )params[1] ) ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Sets the lowest pixel value that PATH_FIND treats as a wall; it is 1
 * at start.
 * @param value New threshold, 1 or more; smaller values leave it unchanged
 * @return The threshold in effect
 */
static int modpathfind_path_wall( INSTANCE * my, intptr_t * params )
{
    return gr_path_wall( params[0] ) ;
}

/* ----------------------------------------------------------------- */
/* exports                                                           */
/* ----------------------------------------------------------------- */

#include "mod_path_exports.h"

/* ----------------------------------------------------------------- */
