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

#include <stdlib.h>

#include "bgdcore.h"
#include "bgdrtm.h"
#include "bgddl.h"
#include "dlvaracc.h"

#include "libgrbase.h"
#include "libvideo.h"
#include "librender.h"
#include "libblit.h"

#include "libscroll.h"

/* --------------------------------------------------------------------------- */

enum {
    CTYPE = 0,
    CNUMBER
};

enum {
    SCROLLS = 0
};

/* --------------------------------------------------------------------------- */

DLVARFIXUP __bgdexport( mod_screen, locals_fixup )[] =
{
    { "ctype"       , NULL, -1, -1 },
    { "cnumber"     , NULL, -1, -1 },

    { NULL          , NULL, -1, -1 }
};

/* --------------------------------------------------------------------------- */

DLVARFIXUP __bgdexport( mod_screen, globals_fixup )[] =
{
    { "scroll"      , NULL, -1, -1 },

    { NULL          , NULL, -1, -1 }
};

/* --------------------------------------------------------------------------- */

/**
 * @brief Sets the rectangle of a region, used to clip drawing. Region 0 is the whole screen and cannot be changed.
 * @param region Number of the region, 1 to 31
 * @param x Left edge, in pixels
 * @param y Top edge, in pixels
 * @param width Width, in pixels
 * @param height Height, in pixels
 * @return The region number, or 0 if the region number is out of range
 */
static int modscreen_define_region( INSTANCE * my, intptr_t * params )
{
    REGION * orig = region_get( params[0] );

    if ( !orig ) return 0 ;

    gr_mark_rect( MIN( orig->x, params[1] ), MIN( orig->y, params[2] ), MAX( orig->x2, params[1] + params[3] ), MAX( orig->y2, params[2] + params[4] ) );
    region_define( params[0], params[1], params[2], params[3], params[4] ) ;

    return params[0] ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Whether the graphic of a process is completely outside a region. For a process with ctype C_SCROLL, the position in the first active scroll of its cnumber is used.
 * @param id Identifier of the process
 * @param region Number of the region, 0 to 31
 * @return 1 if it is outside, 0 if it overlaps the region; also 0 if the process does not exist or has no graphic, or the region is out of range
 */
static int modscreen_out_region( INSTANCE * my, intptr_t * params )
{
    INSTANCE * proc = instance_get( params[0] ) ;
    int region = params[1] ;
    REGION bbox ;
    GRAPH * gr ;

    if ( region < 0 || region > 31 || !proc ) return 0 ;

    gr = instance_graph( proc ) ;
    if ( !gr ) return 0 ;

    instance_get_bbox( proc, gr, &bbox );

    if ( LOCDWORD( mod_screen, proc, CTYPE ) == C_SCROLL )
    {
        scrolldata  * scroll;
        int i;

        if ( GLOEXISTS( mod_screen, SCROLLS ) )
        {
            int cnumber = LOCDWORD( mod_screen, proc, CNUMBER );
            if ( !cnumber ) cnumber = 0xFFFFFFFF ;

            for ( i = 0 ; i < 10 ; i++ )
            {
                scroll = &scrolls[i];

                if ( scroll->active && ( cnumber & ( 1 << i ) ) )
                {
                    bbox.x  -= scroll->posx0 ;
                    bbox.y  -= scroll->posy0 ;
                    bbox.x2 -= scroll->posx0 ;
                    bbox.y2 -= scroll->posy0 ;
                    break;
                }
            }
        }
    }

    return region_is_out( &regions[region], &bbox ) ;
}

/* --------------------------------------------------------------------------- */
/* Funciones gráficas */

/**
 * @brief Draws a map on the background (map 0 of file 0), with its center at a position.
 * @param file Library of the map; 0 for the system library
 * @param graph Code of the map
 * @param x Horizontal position of the center, in pixels
 * @param y Vertical position of the center, in pixels
 * @return 1, or 0 if the map does not exist
 */
static int modscreen_put( INSTANCE * my, intptr_t * params )
{
    GRAPH * map = bitmap_get( params[0], params[1] ) ;

    if ( !map ) return 0 ;

    gr_blit( background, 0, params[2], params[3], 0, map ) ;

    return 1 ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Draws a map on the background (map 0 of file 0), with its center at a position, rotated, scaled and clipped to a region.
 * @param file Library of the map; 0 for the system library
 * @param graph Code of the map
 * @param x Horizontal position of the center, in pixels
 * @param y Vertical position of the center, in pixels
 * @param angle Rotation, in thousandths of a degree
 * @param size Size, in percent (100 is the original size)
 * @param flags Drawing flags, such as B_HMIRROR, B_VMIRROR or B_TRANSLUCENT
 * @param region Region the drawing is clipped to, 0 to 31
 * @return 1, or 0 if the map does not exist or the region is out of range
 */
static int modscreen_xput( INSTANCE * my, intptr_t * params )
{
    int r ;
    GRAPH * map = bitmap_get( params[0], params[1] ) ;
    if ( !map ) return 0 ;

    r = params[7] ;
    if ( r < 0 || r > 31 ) return 0 ;

    if ( params[4] == 0 && params[5] == 100 )
        gr_blit( background, &regions[r], params[2], params[3], params[6], map ) ;
    else
        gr_rotated_blit( background, &regions[r], params[2], params[3], params[6], params[4], params[5], params[5], map ) ;

    return 1 ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Clears the background (map 0 of file 0) and draws a map centered on it, without transparency.
 * @param file Library of the map; 0 for the system library
 * @param graph Code of the map
 * @return 1, or 0 if the map does not exist
 */
static int modscreen_put_screen( INSTANCE * my, intptr_t * params )
{
    int     x, y ;
    GRAPH * map = bitmap_get( params[0], params[1] ) ;

    if ( !map ) return 0;

    x = background->width / 2;
    y = background->height / 2;

    if ( map->ncpoints > 0 && map->cpoints[0].x != CPOINT_UNDEFINED )
    {
        x = x -  map->width  / 2 +  map->cpoints[0].x ;
        y = y -  map->height / 2 +  map->cpoints[0].y ;
    }

    gr_clear( background ) ;
    gr_blit( background, 0, x, y, B_NOCOLORKEY, map ) ;

    return 1 ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Clears the background (map 0 of file 0).
 * @return 1
 */
static int modscreen_clear_screen( INSTANCE * my, intptr_t * params )
{
    gr_clear( background ) ;
    return 1 ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Copies the current screen into a new map of the system library.
 * @return Code of the new map, or 0 if the screen is not available or there is not enough memory
 */
static int modscreen_get_screen( INSTANCE * my, intptr_t * params )
{
    GRAPH * map, * screen = bitmap_get( 0, -1 ) ;

    if ( !screen ) return 0 ;

    map = bitmap_clone( screen ) ;
    if ( !map ) return 0 ;

    map->info_flags = GI_NOCOLORKEY ;
    map->code = bitmap_next_code();

    bitmap_set_cpoint( map, 0, CPOINT_UNDEFINED, CPOINT_UNDEFINED );

    grlib_add_map( 0, map );

    return map->code ;
}

/* ----------------------------------------------------------------- */
/* exports                                                           */
/* ----------------------------------------------------------------- */

#include "mod_screen_exports.h"

/* ----------------------------------------------------------------- */
