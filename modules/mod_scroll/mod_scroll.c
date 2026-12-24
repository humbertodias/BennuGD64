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
#include "libvideo.h"
#include "libscroll.h"

/* --------------------------------------------------------------------------- */

/**
 * @brief Starts a scroll on the screen: a map, optionally over a background map, shown through a region and moved with scroll[number].
 * Processes with ctype C_SCROLL are drawn in it. Starting a running scroll restarts it.
 * @param number Number of the scroll, 0 to 9; other values do nothing
 * @param file Library of the maps; 0 for the system library
 * @param graph Code of the foreground map
 * @param back Code of the background map, which moves at scroll[number].ratio; 0 for none
 * @param region Region of the screen the scroll is shown in, 0 to 31; other values use region 0
 * @param flags Sum of the maps that repeat: 1 (foreground horizontally), 2 (foreground vertically), 4 (background horizontally), 8 (background vertically); a map that does not repeat stops at its edges
 * @return 1
 */
static int mod_scroll_start( INSTANCE * my, intptr_t * params )
{
    scroll_start( params[0], params[1], params[2], params[3], params[4], params[5], 0, 0 ) ;
    return 1 ;
}

/**
 * @brief Starts a scroll drawn on a map: a map, optionally over a background map, shown through a region and moved with scroll[number].
 * Processes with ctype C_SCROLL are drawn in it. Starting a running scroll restarts it.
 * @param number Number of the scroll, 0 to 9; other values do nothing
 * @param file Library of the maps; 0 for the system library
 * @param graph Code of the foreground map
 * @param back Code of the background map, which moves at scroll[number].ratio; 0 for none
 * @param region Region the scroll is shown in, 0 to 31; other values use region 0
 * @param flags Sum of the maps that repeat: 1 (foreground horizontally), 2 (foreground vertically), 4 (background horizontally), 8 (background vertically); a map that does not repeat stops at its edges
 * @param dest_file Library of the map drawn on; 0 for the system library
 * @param dest_graph Code of the map drawn on; 0 for the screen
 * @return 1
 */
static int mod_scroll_start2( INSTANCE * my, intptr_t * params )
{
    scroll_start( params[0], params[1], params[2], params[3], params[4], params[5], params[6], params[7] ) ;
    return 1 ;
}

/**
 * @brief Stops a scroll.
 * @param number Number of the scroll, 0 to 9; other values do nothing
 * @return 1
 */
static int mod_scroll_stop( INSTANCE * my, intptr_t * params )
{
    scroll_stop( params[0] ) ;
    return 1 ;
}

/**
 * @brief Updates the position of a scroll now, following its camera and scroll[number] values, instead of waiting for the next frame.
 * @param number Number of the scroll, 0 to 9; other values do nothing
 * @return 1
 */
static int mod_scroll_move( INSTANCE * my, intptr_t * params )
{
    scroll_update (params[0]) ;
    return 1 ;
}

/* ----------------------------------------------------------------- */
/* exports                                                           */
/* ----------------------------------------------------------------- */

#include "mod_scroll_exports.h"

/* ----------------------------------------------------------------- */

