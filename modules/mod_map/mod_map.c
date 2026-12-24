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

/* --------------------------------------------------------------------------- */

#include <stdlib.h>

#include "bgdrtm.h"

#include "bgddl.h"
#include "dlvaracc.h"
#include "bgd_handles.h"

#include "xstrings.h"
#include "mod_map.h"

#include "librender.h"

#include "bgload.h"

/* --------------------------------------------------------------------------- */

/**
 * @brief Changes a property of a map. Only G_CENTER_X and G_CENTER_Y can be changed; other properties are left alone.
 * @param file Library of the map; 0 for the system library
 * @param graph Code of the map
 * @param info Property: G_CENTER_X or G_CENTER_Y
 * @param value New value, in pixels
 * @return 0 if the map does not exist, 1 otherwise
 */
static int modmap_graphic_set( INSTANCE * my, intptr_t * params )
{
    GRAPH * map ;

    map = bitmap_get( params[0], params[1] ) ;
    if ( !map ) return 0 ;

    switch ( params[2] )
    {
        case 2:     /* g_center_x */
            bitmap_set_cpoint( map, 0, params[3], ( map->ncpoints ) ? ( map->cpoints[0].y ) : ( map->height / 2 ) ) ;
            return 1 ;

        case 3:     /* g_center_y */
            bitmap_set_cpoint( map, 0, ( map->ncpoints ) ? ( map->cpoints[0].x ) : ( map->width / 2 ), params[3] ) ;
            return 1 ;
    }
    return 1 ;
}

/**
 * @brief A property of a map.
 * @param file Library of the map; 0 for the system library
 * @param graph Code of the map
 * @param info Property: G_WIDTH, G_HEIGHT, G_PITCH (bytes per row), G_DEPTH (bits per pixel), G_CENTER_X or G_CENTER_Y
 * @return The value; the center is the middle of the map when it has none. 0 if the map does not exist, 1 for an unknown property
 */
static int modmap_graphic_info( INSTANCE * my, intptr_t * params )
{
    GRAPH * map ;

    map = bitmap_get( params[0], params[1] ) ;
    if ( !map ) return 0 ;

    switch ( params[2] )
    {
        case G_WIDTH:           /* g_wide */
            return map->width ;

        case G_HEIGHT:          /* g_height */
            return map->height ;

        case G_PITCH:           /* g_pitch */
            return map->pitch ;

        case G_DEPTH:           /* g_depth */
            return map->format->depth ;

        case G_CENTER_X:        /* g_center_x */
            if ( map->ncpoints > 0 )
                if ( map->cpoints[0].x != CPOINT_UNDEFINED )
                    return map->cpoints[0].x ;
            return map->width / 2 ;

        case G_CENTER_Y:        /* g_center_y */
            if ( map->ncpoints > 0 )
                if ( map->cpoints[0].y != CPOINT_UNDEFINED )
                    return map->cpoints[0].y ;
            return map->height / 2 ;
    }

    return 1 ;
}

/**
 * @brief Sets a control point of a map. Point 0 is the center.
 * @param file Library of the map; 0 for the system library
 * @param graph Code of the map
 * @param point Number of the point, 0 to 999
 * @param x Horizontal position, in pixels from the left edge
 * @param y Vertical position, in pixels from the top edge
 * @return 1, or -1 if the map does not exist or the point is out of range
 */
static int modmap_set_point( INSTANCE * my, intptr_t * params )
{
    GRAPH * bmp = bitmap_get( params[0], params[1] ) ;
    if ( !bmp || params[2] < 0 || params[2] > 999 ) return -1 ;
    bitmap_set_cpoint( bmp, ( uint32_t )params[2], params[3], params[4] );
    return 1 ;
}

/**
 * @brief Sets the center (control point 0) of a map.
 * @param file Library of the map; 0 for the system library
 * @param graph Code of the map
 * @param x Horizontal position, in pixels from the left edge
 * @param y Vertical position, in pixels from the top edge
 * @return 1, or -1 if the map does not exist
 */
static int modmap_set_center( INSTANCE * my, intptr_t * params )
{
    GRAPH * bmp = bitmap_get( params[0], params[1] ) ;
    if ( !bmp ) return -1 ;
    bitmap_set_cpoint( bmp, 0, params[2], params[3] );
    return 1 ;
}

/**
 * @brief Reads a control point of a map. Point 0 is the center; without one, the middle of the map.
 * @param file Library of the map; 0 for the system library
 * @param graph Code of the map
 * @param point Number of the point
 * @param x Variable that receives the horizontal position
 * @param y Variable that receives the vertical position
 * @return 1, or 0 if the map or the point does not exist
 */
static int modmap_get_point( INSTANCE * my, intptr_t * params )
{
    GRAPH * bmp ;

    bmp = bitmap_get( params[0], params[1] ) ;
    if ( !bmp ) return 0 ;

    /* Use the center as control point if it is not there */
    if ( params[2] == 0 && ( bmp->ncpoints == 0 || bmp->cpoints[0].x == CPOINT_UNDEFINED ) )
    {
        { *( int32_t * )bgd_ptr( params[3] ) = bmp->width / 2; BGD_TRACE(editor_native_move()); }
        { *( int32_t * )bgd_ptr( params[4] ) = bmp->height / 2; BGD_TRACE(editor_native_move()); }
        return 1 ;
    }

    if (( uint32_t )params[2] >= bmp->ncpoints || params[2] < 0 )
        return 0 ;
    if ( bmp->cpoints[params[2]].x == CPOINT_UNDEFINED && bmp->cpoints[params[2]].y == CPOINT_UNDEFINED )
        return 0;

    { *( int32_t * )bgd_ptr( params[3] ) = bmp->cpoints[params[2]].x ; BGD_TRACE(editor_native_move()); }
    { *( int32_t * )bgd_ptr( params[4] ) = bmp->cpoints[params[2]].y ; BGD_TRACE(editor_native_move()); }
    return 1 ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Loads a PNG image into the system library.
 * @param filename Path of the file
 * @return Code of the new map, or 0 on error
 */
static int modmap_load_png( INSTANCE * my, intptr_t * params )
{
    int r = gr_load_png( string_get( params[0] ) ) ;
    string_discard( params[0] ) ;
    return r ;
}

/**
 * @brief Loads a PCX image into the system library.
 * @param filename Path of the file
 * @return Code of the new map, or 0 on error
 */
static int modmap_load_pcx( INSTANCE * my, intptr_t * params )
{
    int r = ( int ) gr_load_pcx( string_get( params[0] ) ) ;
    string_discard( params[0] ) ;
    return r ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Saves a map as a PNG file.
 * @param file Library of the map; 0 for the system library
 * @param graph Code of the map
 * @param filename Path of the file
 * @return 1, or 0 on error
 */
static int modmap_save_png( INSTANCE * my, intptr_t * params )
{
    int r = ( int ) gr_save_png( bitmap_get( params[0], params[1] ), string_get( params[2] ) ) ;
    string_discard( params[2] ) ;
    return r ;
}

/* ---------------------------------------------------------------------- */

/**
 * @brief The pixels of a map, to read or write them directly.
 * @param file Library of the map; file 0 and graph 0 give the background
 * @param graph Code of the map
 * @return Pointer to the pixels, or 0 if the map does not exist
 */
static int modmap_map_buffer( INSTANCE * my, intptr_t * params )
{
    GRAPH * map ;

    if ( params[0] || params[1] )
        map = bitmap_get( params[0], params[1] ) ;
    else
        map = background ;

    return map ? bgd_handle_put( map->data ) : 0 ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Fills a map with a color.
 * @param file Library of the map; 0 for the system library
 * @param graph Code of the map
 * @param color Color, as RGB() returns for the map's depth; 0 clears it
 * @return 1
 */
static int modmap_map_clear( INSTANCE * my, intptr_t * params )
{
    GRAPH *map = bitmap_get( params[0], params[1] ) ;
    if ( map ) gr_clear_as( map, params[2] ) ;
    return 1 ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Creates a cleared map in the system library.
 * @param width Width in pixels
 * @param height Height in pixels
 * @param depth Bits per pixel, such as 8, 16 or 32
 * @return Code of the new map, or 0 on error
 */
static int modmap_new_map( INSTANCE * my, intptr_t * params )
{
    GRAPH * map ;
    map = bitmap_new_syslib( params[0], params[1], params[2] ) ;
    if ( map ) gr_clear( map );
    return map ? map->code : 0 ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Creates a map in the system library.
 * @param width Width in pixels
 * @param height Height in pixels
 * @param depth Bits per pixel, such as 8, 16 or 32
 * @param flags B_CLEAR to clear it; 0 leaves its pixels undefined
 * @return Code of the new map, or 0 on error
 */
static int modmap_new_map_extend( INSTANCE * my, intptr_t * params )
{
    GRAPH * map ;
    map = bitmap_new_syslib( params[0], params[1], params[2] ) ;
    if ( map && ( params[3] & B_CLEAR )) gr_clear( map );
    return map ? map->code : 0 ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Copies a map into a new map of the system library.
 * @param file Library of the map; 0 for the system library
 * @param graph Code of the map
 * @return Code of the copy, or 0 on error
 */
static int modmap_map_clone( INSTANCE * my, intptr_t * params )
{
    GRAPH * origin, * map = NULL ;
    origin = bitmap_get( params[0], params[1] ) ;
    if ( origin ) map = bitmap_clone( origin ) ;
    if ( !map ) return 0;
    map->code = bitmap_next_code();
    grlib_add_map( 0, map );
    return map->code ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Draws a map onto another map of the same library.
 * @param file Library of both maps
 * @param dest Code of the map drawn on
 * @param graph Code of the map to draw
 * @param x Horizontal position of the drawn map's center
 * @param y Vertical position of the drawn map's center
 * @return 1, or 0 if a map does not exist
 */
static int modmap_map_put( INSTANCE * my, intptr_t * params )
{
    GRAPH * dest = bitmap_get( params[0], params[1] ) ;
    GRAPH * orig = bitmap_get( params[0], params[2] ) ;

    if ( !dest || !orig ) return 0 ;

    gr_blit( dest, NULL, params[3], params[4], 0, orig ) ;
    return 1 ;
}

/* --------------------------------------------------------------------------- */
/**
 * @brief Draws a map onto another map of the same library, rotated, scaled and with flags.
 * @param file Library of both maps
 * @param dest Code of the map drawn on
 * @param graph Code of the map to draw
 * @param x Horizontal position of the drawn map's center
 * @param y Vertical position of the drawn map's center
 * @param angle Rotation, in thousandths of a degree
 * @param size Scale, in percent; 100 is the original size
 * @param flags Drawing flags, such as B_HMIRROR, B_VMIRROR, B_TRANSLUCENT or B_NOCOLORKEY
 * @return 1, or 0 if a map does not exist
 */
static int modmap_map_xput( INSTANCE * my, intptr_t * params )
{
    GRAPH * dest = bitmap_get( params[0], params[1] ) ;
    GRAPH * orig = bitmap_get( params[0], params[2] ) ;

    if ( !dest || !orig ) return 0;

    if ( params[5] == 0 && params[6] == 100 )
        gr_blit( dest, 0, params[3], params[4], params[7], orig ) ;
    else
        gr_rotated_blit( dest, 0, params[3], params[4], params[7], params[5], params[6], params[6], orig ) ;
    return 1 ;
}

/* --------------------------------------------------------------------------- */
/**
 * @brief Draws a map onto another map, from any library, rotated, scaled on each axis and with flags.
 * @param dest_file Library of the map drawn on
 * @param dest_graph Code of the map drawn on
 * @param file Library of the map to draw
 * @param graph Code of the map to draw
 * @param x Horizontal position of the drawn map's center
 * @param y Vertical position of the drawn map's center
 * @param angle Rotation, in thousandths of a degree
 * @param size_x Horizontal scale, in percent; 100 is the original size
 * @param size_y Vertical scale, in percent; 100 is the original size
 * @param flags Drawing flags, such as B_HMIRROR, B_VMIRROR, B_TRANSLUCENT or B_NOCOLORKEY
 * @return 1, or 0 if a map does not exist
 */
static int modmap_map_xputnp( INSTANCE * my, intptr_t * params )
{
    GRAPH * dest = bitmap_get( params[0], params[1] ) ;
    GRAPH * orig = bitmap_get( params[2], params[3] ) ;

    if ( !dest || !orig ) return 0 ;

    if ( params[6] == 0 && params[7] == 100 && params[8] == 100 )
        gr_blit( dest, 0, params[4], params[5], params[9], orig ) ;
    else
        gr_rotated_blit( dest, 0, params[4], params[5], params[9], params[6], params[7], params[8], orig ) ;
    return 1 ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief The name of a map.
 * @param file Library of the map; 0 for the system library
 * @param graph Code of the map
 * @return The name; an empty string if the map does not exist
 */
static int modmap_map_name( INSTANCE * my, intptr_t * params )
{
    GRAPH * map = bitmap_get( params[0], params[1] );
    int result;

    if ( !map ) return 0;
    result = string_new( map->name );
    string_use( result );
    return result;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Renames a map.
 * @param file Library of the map; 0 for the system library
 * @param graph Code of the map
 * @param name New name; a long one is cut short
 * @return 0
 */
static int modmap_map_set_name( INSTANCE * my, intptr_t * params )
{
    GRAPH * map = bitmap_get( params[0], params[1] );
    const char * ptr = string_get( params[2] ) ;
    if ( map )
    {
        strncpy( map->name, ptr, sizeof( map->name ) );
        map->name[sizeof( map->name )-1] = 0;
    }
    string_discard( params[2] );
    return 0;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Whether a map exists.
 * @param file Library of the map; 0 for the system library
 * @param graph Code of the map
 * @return 1 if it exists, 0 otherwise
 */
static int modmap_map_exists( INSTANCE * my, intptr_t * params )
{
    GRAPH * map = bitmap_get( params[0], params[1] );
    return map == NULL ? 0 : 1 ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Copies a rectangle of one map onto another map of the same library. The rectangle is clipped to both maps.
 * @param file Library of both maps
 * @param dest Code of the map drawn on
 * @param dest_x Horizontal position of the rectangle in the map drawn on
 * @param dest_y Vertical position of the rectangle in the map drawn on
 * @param graph Code of the map to copy from
 * @param x Left edge of the rectangle in the map copied from
 * @param y Top edge of the rectangle in the map copied from
 * @param width Width of the rectangle
 * @param height Height of the rectangle
 * @param flags Drawing flags, such as B_HMIRROR, B_VMIRROR or B_TRANSLUCENT
 * @return 1, or 0 if a map does not exist or nothing is left to copy
 */
static int modmap_map_block_copy( INSTANCE * my, intptr_t * params )
{
    GRAPH * dest, * orig ;
    REGION clip ;
    int centerx, centery, flag ;
    uint32_t x, y, w, h, dx, dy ;

    dest = bitmap_get( params[0], params[1] ) ;
    if ( !dest ) return 0;

    orig = bitmap_get( params[0], params[4] ) ;
    if ( !orig ) return 0;

    x  = params[5] ;
    y  = params[6] ;
    w  = params[7] ;
    h  = params[8] ;
    dx = params[2] ;
    dy = params[3] ;
    flag = params[9] ;

    if ( orig->ncpoints > 0 && orig->cpoints[0].x != CPOINT_UNDEFINED )
    {
        centerx = orig->cpoints[0].x ;
        centery = orig->cpoints[0].y ;
    }
    else
    {
        centery = orig->height / 2 ;
        centerx = orig->width / 2 ;
    }

    if ( flag & B_HMIRROR ) centerx = orig->width - 1 - centerx;
    if ( flag & B_VMIRROR ) centery = orig->height - 1 - centery;

    if ( x < 0 )
    {
        dx += x ;
        w  += x ;
        x   = 0 ;
    }
    if ( y < 0 )
    {
        dy += y ;
        h  += y ;
        y   = 0 ;
    }
    if ( dx < 0 )
    {
        x += dx ;
        w += dx ;
        dx = 0 ;
    }
    if ( dy < 0 )
    {
        y += dy ;
        h += dy ;
        dy = 0 ;
    }

    if ( x + w > orig->width ) w = orig->width - x ;

    if ( y + h > orig->height ) h = orig->height - y ;

    if ( dx + w > dest->width ) w = dest->width - dx ;

    if ( dy + h > dest->height ) h = dest->height - dy ;

    if ( w <= 0 || h <= 0 ) return 0;

    clip.x = dx ;
    clip.y = dy ;
    clip.x2 = dx + w - 1 ;
    clip.y2 = dy + h - 1 ;
    gr_blit( dest, &clip, dx - x + centerx, dy - y + centery, flag, orig ) ;

    return 1 ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Loads a MAP file into the system library.
 * @param filename Path of the file
 * @return Code of the new map, or 0 on error
 */
static int modmap_load_map( INSTANCE * my, intptr_t * params )
{
    int r = gr_load_map( string_get( params[0] ) ) ;
    string_discard( params[0] ) ;
    return r ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Removes a map from memory.
 * @param file Library of the map; 0 for the system library
 * @param graph Code of the map
 * @return 1, or 0 if the map does not exist
 */
static int modmap_unload_map( INSTANCE * my, intptr_t * params )
{
    return grlib_unload_map( params[0], params[1] ) ;
}

/* ---------------------------------------------------------------------- */

/**
 * @brief Saves a map as a MAP file.
 * @param file Library of the map; 0 for the system library
 * @param graph Code of the map
 * @param filename Path of the file
 * @return 1, or 0 on error
 */
static int modmap_save_map( INSTANCE * my, intptr_t * params )
{
    int r = ( int ) gr_save_map( bitmap_get( params[0], params[1] ), ( char * )string_get( params[2] ) ) ;
    string_discard( params[2] ) ;
    return r ;
}

/* ---------------------------------------------------------------------- */

/**
 * @brief Loads a palette from a PAL, MAP, FPG, FNT or PNG file and makes it the system palette.
 * @param filename Path of the file
 * @return Palette identifier, for the other PAL_* functions; 0 on error
 */
static int modmap_load_pal( INSTANCE * my, intptr_t * params )
{
    int r = gr_load_pal( string_get( params[0] ) ) ;
    string_discard( params[0] ) ;
    return r ;
}

/* ---------------------------------------------------------------------- */

/**
 * @brief Saves a palette as a PAL file.
 * @param filename Path of the file
 * @param palette Palette identifier
 * @return 1, or 0 on error
 */
static int modmap_save_pal( INSTANCE * my, intptr_t * params )
{
    int r = gr_save_pal( string_get( params[0] ), ( PALETTE * )bgd_handle_get( params[1] ) );
    string_discard( params[0] );
    return r;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Saves the system palette as a PAL file.
 * @param filename Path of the file
 * @return 1, or 0 on error
 */
static int modmap_save_system_pal( INSTANCE * my, intptr_t * params )
{
    int r = gr_save_system_pal( string_get( params[0] ) );
    string_discard( params[0] );
    return r;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Replaces the colors of an 8-bit map through a table: each pixel of color n becomes table[n].
 * @param file Library of the map; 0 for the system library
 * @param graph Code of the map
 * @param table Pointer to 256 integers
 * @return 1, 0 if the map is not 8-bit, or -1 if it does not exist
 */
static int modmap_convert_palette( INSTANCE * my, intptr_t * params )
{
    GRAPH * map = bitmap_get( params[0], params[1] ) ;
    int * newpal = ( int * ) params[2];
    uint32_t x, y ;
    uint8_t * orig, * ptr ;

    if ( !map ) return -1 ;
    if ( map->format->depth != 8 ) return 0;

    orig = ( uint8_t * )map->data ;
    for ( y = 0 ; y < map->height; y++ )
    {
        ptr = orig + map->pitch * y ;
        for ( x = 0 ; x < map->width ; x++, ptr++ ) *ptr = newpal[*ptr] ;
    }

    map->modified = 1;

    return 1 ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Changes colors of the system palette.
 * @param first First color to change, 0 to 255
 * @param count Number of colors
 * @param data Pointer to 3 bytes per color, red, green and blue from 0 to 255
 * @return 1
 */
static int modmap_set_colors( INSTANCE * my, intptr_t * params )
{
    gr_set_colors( params[0], params[1], ( uint8_t * )params[2] ) ;
    return 1 ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Reads colors of the system palette.
 * @param first First color to read, 0 to 255
 * @param count Number of colors
 * @param data Pointer that receives 3 bytes per color, red, green and blue from 0 to 255
 * @return 1
 */
static int modmap_get_colors( INSTANCE * my, intptr_t * params )
{
    gr_get_colors( params[0], params[1], ( uint8_t * )params[2] ) ;
    return 1 ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Rotates a range of colors of the system palette.
 * @param first First color of the range, 0 to 255
 * @param count Number of colors in the range
 * @param step Positions to move; the sign gives the direction
 * @return 1
 */
static int modmap_roll_palette( INSTANCE * my, intptr_t * params )
{
    gr_roll_palette( params[0], params[1], params[2] ) ;
    return 1 ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief The color of the system palette nearest to a red, green and blue value.
 * @param r Red, 0 to 255
 * @param g Green, 0 to 255
 * @param b Blue, 0 to 255
 * @return Color index, 0 to 255
 */
static int modmap_find_color( INSTANCE * my, intptr_t * params )
{
    return gr_find_nearest_color( params[0], params[1], params[2] ) ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief The color of a palette nearest to a red, green and blue value.
 * @param palette Palette identifier; 0 for the system palette
 * @param r Red, 0 to 255
 * @param g Green, 0 to 255
 * @param b Blue, 0 to 255
 * @return Color index, 0 to 255
 */
static int modmap_find_color2( INSTANCE * my, intptr_t * params )
{
    return find_nearest_color( ( PALETTE * )bgd_handle_get( params[0] ), 0, 255, params[1], params[2], params[3] ) ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief The color of an 8-bit map's palette nearest to a red, green and blue value.
 * @param file Library of the map; 0 for the system library
 * @param graph Code of the map
 * @param r Red, 0 to 255
 * @param g Green, 0 to 255
 * @param b Blue, 0 to 255
 * @return Color index, 0 to 255; 0 if the map does not exist or is not 8-bit
 */
static int modmap_find_color3( INSTANCE * my, intptr_t * params )
{
    GRAPH * bmp = bitmap_get( params[0], params[1] ) ;
    if ( !bmp || bmp->format->depth != 8 ) return 0 ;
    return find_nearest_color( bmp->format->palette, 0, 255, params[2], params[3], params[4] ) ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Splits a color of the screen's depth into red, green and blue.
 * @param color Color
 * @param r Variable that receives red, 0 to 255
 * @param g Variable that receives green, 0 to 255
 * @param b Variable that receives blue, 0 to 255
 * @return 1
 */
static int modmap_get_rgb( INSTANCE * my, intptr_t * params )
{
    gr_get_rgb( params[0], ( int * )params[1], ( int * )params[2], ( int * )params[3] ) ;
    return 1 ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Splits a color of the screen's depth into red, green, blue and alpha. Alpha is set at 32 bits only.
 * @param color Color
 * @param r Variable that receives red, 0 to 255
 * @param g Variable that receives green, 0 to 255
 * @param b Variable that receives blue, 0 to 255
 * @param a Variable that receives alpha, 0 to 255
 * @return 1
 */
static int modmap_get_rgba( INSTANCE * my, intptr_t * params )
{
    gr_get_rgba( params[0], ( int * )params[1], ( int * )params[2], ( int * )params[3], ( int * )params[4] ) ;
    return 1 ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief A color for the screen's depth; at 8 bits, the nearest color of the system palette.
 * @param r Red, 0 to 255
 * @param g Green, 0 to 255
 * @param b Blue, 0 to 255
 * @return The color; at 16 bits, black is 1, since 0 is transparent
 */
static int modmap_rgb( INSTANCE * my, intptr_t * params )
{
    return gr_rgb( params[0], params[1], params[2] );
}

/* --------------------------------------------------------------------------- */

/**
 * @brief A color with alpha for the screen's depth. Alpha counts at 32 bits only; at 8 bits, the nearest color of the system palette.
 * @param r Red, 0 to 255
 * @param g Green, 0 to 255
 * @param b Blue, 0 to 255
 * @param a Alpha, 0 (transparent) to 255 (opaque)
 * @return The color
 */
static int modmap_rgba( INSTANCE * my, intptr_t * params )
{
    return gr_rgba( params[0], params[1], params[2], params[3] );
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Splits a color of a given depth into red, green and blue.
 * @param color Color
 * @param r Variable that receives red, 0 to 255
 * @param g Variable that receives green, 0 to 255
 * @param b Variable that receives blue, 0 to 255
 * @param depth Bits per pixel of the color
 * @return 1
 */
static int modmap_get_rgb_depth( INSTANCE * my, intptr_t * params )
{
    gr_get_rgb_depth( params[4], params[0], ( int * )params[1], ( int * )params[2], ( int * )params[3] ) ;
    return 1 ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Splits a color of a given depth into red, green, blue and alpha. Alpha is set at 32 bits only.
 * @param color Color
 * @param r Variable that receives red, 0 to 255
 * @param g Variable that receives green, 0 to 255
 * @param b Variable that receives blue, 0 to 255
 * @param a Variable that receives alpha, 0 to 255
 * @param depth Bits per pixel of the color
 * @return 1
 */
static int modmap_get_rgba_depth( INSTANCE * my, intptr_t * params )
{
    gr_get_rgba_depth( params[5], params[0], ( int * )params[1], ( int * )params[2], ( int * )params[3], ( int * )params[4] ) ;
    return 1 ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief A color for a given depth; at 8 bits or less, the nearest color of the system palette.
 * @param r Red, 0 to 255
 * @param g Green, 0 to 255
 * @param b Blue, 0 to 255
 * @param depth Bits per pixel
 * @return The color; at 16 bits, black is 1, since 0 is transparent
 */
static int modmap_rgb_depth( INSTANCE * my, intptr_t * params )
{
    return params[3] > 8 ?
            gr_rgb_depth( params[3], params[0], params[1], params[2] ) :
            gr_find_nearest_color( params[0], params[1], params[2] ) ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief A color with alpha for a given depth. Alpha counts at 32 bits only; at 8 bits or less, the nearest color of the system palette.
 * @param r Red, 0 to 255
 * @param g Green, 0 to 255
 * @param b Blue, 0 to 255
 * @param a Alpha, 0 (transparent) to 255 (opaque)
 * @param depth Bits per pixel
 * @return The color
 */
static int modmap_rgba_depth( INSTANCE * my, intptr_t * params )
{
    return params[4] > 8 ?
            gr_rgba_depth( params[4], params[0], params[1], params[2], params[3] ) :
            gr_find_nearest_color( params[0], params[1], params[2] ) ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Splits a color of a map's depth into red, green and blue.
 * @param file Library of the map; 0 for the system library
 * @param graph Code of the map
 * @param color Color
 * @param r Variable that receives red, 0 to 255
 * @param g Variable that receives green, 0 to 255
 * @param b Variable that receives blue, 0 to 255
 * @return 1, or 0 if the map does not exist (the variables are left unchanged)
 */
static int modmap_get_rgb_map( INSTANCE * my, intptr_t * params )
{
    GRAPH * bmp = bitmap_get( params[0], params[1] ) ;
    if ( !bmp ) return 0 ;
    _get_rgb( bmp->format, params[2], ( int * )params[3], ( int * )params[4], ( int * )params[5] ) ;
    return 1 ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Splits a color of a map's depth into red, green, blue and alpha. Alpha is set at 32 bits only.
 * @param file Library of the map; 0 for the system library
 * @param graph Code of the map
 * @param color Color
 * @param r Variable that receives red, 0 to 255
 * @param g Variable that receives green, 0 to 255
 * @param b Variable that receives blue, 0 to 255
 * @param a Variable that receives alpha, 0 to 255
 * @return 1, or 0 if the map does not exist (the variables are left unchanged)
 */
static int modmap_get_rgba_map( INSTANCE * my, intptr_t * params )
{
    GRAPH * bmp = bitmap_get( params[0], params[1] ) ;
    if ( !bmp ) return 0 ;
    _get_rgba( bmp->format, params[2], ( int * )params[3], ( int * )params[4], ( int * )params[5], ( int * )params[6] ) ;
    return 1 ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief A color for a map's depth; at 8 bits, the nearest color of the map's palette.
 * @param file Library of the map; 0 for the system library
 * @param graph Code of the map
 * @param r Red, 0 to 255
 * @param g Green, 0 to 255
 * @param b Blue, 0 to 255
 * @return The color; 0 if the map does not exist
 */
static int modmap_rgb_map( INSTANCE * my, intptr_t * params )
{
    GRAPH * bmp = bitmap_get( params[0], params[1] ) ;
    if ( !bmp ) return 0 ;
    return _rgb( bmp->format, params[2], params[3], params[4] ) ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief A color with alpha for a map's depth. Alpha counts at 32 bits only; at 8 bits, the nearest color of the map's palette.
 * @param file Library of the map; 0 for the system library
 * @param graph Code of the map
 * @param r Red, 0 to 255
 * @param g Green, 0 to 255
 * @param b Blue, 0 to 255
 * @param a Alpha, 0 (transparent) to 255 (opaque)
 * @return The color; 0 if the map does not exist
 */
static int modmap_rgba_map( INSTANCE * my, intptr_t * params )
{
    GRAPH * bmp = bitmap_get( params[0], params[1] ) ;
    if ( !bmp ) return 0 ;
    return _rgba( bmp->format, params[2], params[3], params[4], params[5] ) ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Starts fading the screen's colors towards a level per component. FADING is 1 while it runs.
 * @param r Red level, 0 to 200: 0 is black, 100 the normal colors, 200 the brightest
 * @param g Green level, 0 to 200
 * @param b Blue level, 0 to 200
 * @param speed Step per frame; it takes 64 / speed frames
 * @return 1
 */
static int modmap_fade( INSTANCE * my, intptr_t * params )
{
    gr_fade_init( params[0], params[1], params[2], params[3] );
    return 1 ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Starts fading the screen back to its normal colors, in 4 frames.
 * @return 1
 */
static int modmap_fade_on( INSTANCE * my, intptr_t * params )
{
    gr_fade_init( 100, 100, 100, 16 ) ;
    return 1 ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Starts fading the screen to black, in 4 frames.
 * @return 1
 */
static int modmap_fade_off( INSTANCE * my, intptr_t * params )
{
    gr_fade_init( 0, 0, 0, 16 ) ;
    return 1;
}

/* --------------------------------------------------------------------------- */
/* Palette */

/**
 * @brief Creates a palette, a copy of the system palette.
 * @return Palette identifier
 */
static int modmap_pal_create( INSTANCE * my, intptr_t * params )
{
    return bgd_handle_put( pal_new(( PALETTE * )NULL ) ) ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Creates a copy of a palette.
 * @param palette Palette identifier; 0 copies the system palette
 * @return Identifier of the copy
 */
static int modmap_pal_clone( INSTANCE * my, intptr_t * params )
{
    return bgd_handle_put( pal_new(( PALETTE * )bgd_handle_get( params[0] ) ) ) ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Removes a palette from memory.
 * @param palette Palette identifier
 * @return 1
 */
static int modmap_pal_unload( INSTANCE * my, intptr_t * params )
{
    pal_destroy(( PALETTE * )bgd_handle_get( params[0] ) ) ;
    bgd_handle_free( params[0] );
    return 1;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Applies changes to every palette, at depths above 8 bits.
 * @return 1
 */
static int modmap_pal_refresh( INSTANCE * my, intptr_t * params )
{
    pal_refresh( NULL ) ;
    return 1;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Applies changes to a palette, at depths above 8 bits.
 * @param palette Palette identifier
 * @return 1
 */
static int modmap_pal_refresh_2( INSTANCE * my, intptr_t * params )
{
    pal_refresh(( PALETTE * )bgd_handle_get( params[0] ) );
    return 1;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Gives an 8-bit map a palette.
 * @param file Library of the map; 0 for the system library
 * @param graph Code of the map
 * @param palette Palette identifier
 * @return 1, or 0 if the map does not exist or is not 8-bit
 */
static int modmap_pal_map_assign( INSTANCE * my, intptr_t * params )
{
    return pal_map_assign( params[0], params[1], ( PALETTE * )bgd_handle_get( params[2] ) );
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Removes the palette of an 8-bit map, which then uses the system palette.
 * @param file Library of the map; 0 for the system library
 * @param graph Code of the map
 * @return 1, or 0 if the map does not exist or is not 8-bit
 */
static int modmap_pal_map_remove( INSTANCE * my, intptr_t * params )
{
    return pal_map_remove( params[0], params[1] );
}

/* --------------------------------------------------------------------------- */

/**
 * @brief The palette of an 8-bit map.
 * @param file Library of the map; 0 for the system library
 * @param graph Code of the map
 * @return Palette identifier, or 0 if the map does not exist or is not 8-bit
 */
static int modmap_pal_map_getid( INSTANCE * my, intptr_t * params )
{
    GRAPH * bmp = bitmap_get( params[0], params[1] ) ;
    if ( !bmp || bmp->format->depth != 8 ) return 0 ;
    return bgd_handle_put( bmp->format->palette ) ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Copies a palette into the system palette.
 * @param palette Palette identifier
 * @return 1, or 0 if the palette does not exist
 */
static int modmap_set_system_pal( INSTANCE * my, intptr_t * params )
{
    PALETTE * pal = ( PALETTE * )bgd_handle_get( params[0] );
    if ( pal && pal_set(( PALETTE * )NULL, 0, 256, ( uint8_t * )pal->rgb ) )
    {
        pal_refresh( sys_pixel_format->palette );
        return 1;
    }
    return 0;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Sets the 256 colors of the system palette.
 * @param data Pointer to 768 bytes: red, green and blue from 0 to 255 for each color
 * @return 1
 */
static int modmap_set_system_pal_raw( INSTANCE * my, intptr_t * params )
{
    if ( pal_set(( PALETTE * )NULL, 0, 256, ( uint8_t * )params[0] ) )
    {
        pal_refresh( sys_pixel_format->palette );
        return 1;
    }
    return 0;
}

/* ---------------------------------------------------------------------- */

/**
 * @brief Changes colors of a palette.
 * @param palette Palette identifier; 0 for the system palette
 * @param first First color to change, 0 to 255
 * @param count Number of colors
 * @param data Pointer to 3 bytes per color, red, green and blue from 0 to 255
 * @return 1, or 0 if the range is invalid
 */
static int modmap_pal_set( INSTANCE * my, intptr_t * params )
{
    int ret = pal_set(( PALETTE * )bgd_handle_get( params[0] ), params[1], params[2], ( uint8_t * )params[3] ) ;
    if ( ret && !params[0] ) pal_refresh( sys_pixel_format->palette );
    return ret;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Reads colors of a palette.
 * @param palette Palette identifier; 0 for the system palette
 * @param first First color to read, 0 to 255
 * @param count Number of colors
 * @param data Pointer that receives 3 bytes per color, red, green and blue from 0 to 255
 * @return 1, or 0 if the range is invalid
 */
static int modmap_pal_get( INSTANCE * my, intptr_t * params )
{
    return ( pal_get(( PALETTE * )bgd_handle_get( params[0] ), params[1], params[2], ( uint8_t * )params[3] ) ) ;
}

/* ---------------------------------------------------------------------- */

/* Funciones de FPG */

/**
 * @brief Loads an FPG file as a new library.
 * @param filename Path of the file
 * @return Library number, or -1 on error
 */
static int modmap_load_fpg( INSTANCE * my, intptr_t * params )
{
    int r;
    r = gr_load_fpg( string_get( params[0] ) ) ;
    string_discard( params[0] ) ;
    return r ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Saves a library as an FPG file. All its maps must have the same depth.
 * @param file Library number
 * @param filename Path of the file
 * @return 1, or 0 on error
 */
static int modmap_save_fpg( INSTANCE * my, intptr_t * params )
{
    int r;
    r = gr_save_fpg( params[0], string_get( params[1] ) ) ;
    string_discard( params[1] ) ;
    return r ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Removes a library and its maps from memory.
 * @param file Library number
 * @return 1
 */
static int modmap_unload_fpg( INSTANCE * my, intptr_t * params )
{
    grlib_destroy( params[0] ) ;
    return 1 ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Whether a library exists.
 * @param file Library number
 * @return 1 if it exists, 0 otherwise
 */
static int modmap_fpg_exists( INSTANCE * my, intptr_t * params )
{
    GRLIB * lib = grlib_get( params[0] );
    return lib == NULL ? 0 : 1;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Copies a map into a library, replacing the map with the same code.
 * @param file Library that receives the copy
 * @param graph Code of the copy, 1 to 999; any other code puts it in the system library
 * @param source_file Library of the map to copy
 * @param source_graph Code of the map to copy
 * @return The code, 0 if the map to copy does not exist, or -1 on error
 */
static int modmap_fpg_add( INSTANCE * my, intptr_t * params )
{
    GRAPH * orig = bitmap_get( params[2], params[3] );
    GRAPH * dest ;

    if ( orig == NULL ) return 0;
    dest = bitmap_clone( orig ) ;
    dest->code = params[1] ;

    return grlib_add_map( params[0], dest );
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Creates an empty library.
 * @return Library number, or -1 on error
 */
static int modmap_fpg_new( INSTANCE * my, intptr_t * params )
{
    return grlib_new();
}

/* --------------------------------------------------------------------------- */
/* --------------------------------------------------------------------------- */
/* --------------------------------------------------------------------------- */

/* --------------------------------------------------------------------------- */
/**
 * @brief Loads an FNT font.
 * @param filename Path of the file
 * @return Font number, or -1 on error
 */
static int modmap_load_fnt( INSTANCE * my, intptr_t * params )
{
    int r = gr_font_load( ( char * )string_get( params[0] ) );
    string_discard( params[0] ) ;
    return r ;
}

/* --------------------------------------------------------------------------- */
/* --------------------------------------------------------------------------- */
/* --------------------------------------------------------------------------- */

/* --------------------------------------------------------------------------- */
/**
 * @brief Loads a BDF font.
 * @param filename Path of the file
 * @return Font number, or -1 on error
 */
static int modmap_load_bdf( INSTANCE * my, intptr_t * params )
{
    int r = gr_load_bdf( ( char * )string_get( params[0] ) ) ;
    string_discard( params[0] ) ;
    return r ;
}

/* --------------------------------------------------------------------------- */
/**
 * @brief Removes a font from memory. Font 0, the system font, is kept.
 * @param font Font number
 * @return 0
 */
static int modmap_unload_fnt( INSTANCE * my, intptr_t * params )
{
    if ( params[0] > 0 ) gr_font_destroy( params[0] );
    return 0;
}

/* --------------------------------------------------------------------------- */
/**
 * @brief Creates an empty font with the CP850 character set.
 * @param depth Bits per pixel, such as 1, 8, 16 or 32
 * @return Font number, or -1 on error
 */
static int modmap_fnt_new( INSTANCE * my, intptr_t * params )
{
    return gr_font_new( CHARSET_CP850, params[0] );
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Creates an empty font.
 * @param charset CHARSET_CP850 or CHARSET_ISO8859
 * @param depth Bits per pixel, such as 1, 8, 16 or 32
 * @return Font number, or -1 on error
 */
static int modmap_fnt_new_charset( INSTANCE * my, intptr_t * params )
{
    return gr_font_new( params[0], params[1] );
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Creates a font from a map with the characters in a grid of equal cells, left to right and top to bottom.
 * @param file Library of the map; 0 for the system library
 * @param graph Code of the map
 * @param charset CHARSET_CP850 or CHARSET_ISO8859
 * @param width Width of a cell, in pixels
 * @param height Height of a cell, in pixels
 * @param first Character in the first cell
 * @param last Last character to take
 * @param flags NFB_FIXEDWIDTH to keep every character as wide as its cell; NFB_VARIABLEWIDTH to trim it
 * @return Font number, or -1 on error
 */
static int modmap_fnt_new_from_bitmap( INSTANCE * my, intptr_t * params )
{
    GRAPH * bmp = bitmap_get( params[0], params[1] ) ;
    if ( !bmp ) return -1;
    return gr_font_newfrombitmap( bmp, params[2], params[3], params[4], params[5], params[6], params[7] );
}

/* --------------------------------------------------------------------------- */
/**
 * @brief Copies a character of a font into a new map of the system library. Control point 1 of the map holds the character's offset and point 2 its advance.
 * @param font Font number
 * @param glyph Character code, 0 to 255
 * @return Code of the new map, or 0 if the character has no image
 */
static int modmap_get_glyph( INSTANCE * my, intptr_t * params )
{
    FONT  * font = gr_font_get( params[0] );
    GRAPH * map ;
    unsigned char c = params[1];

    if ( !font ) return 0;
    if ( font->charset == /*CHARSET_CP850*/ CHARSET_ISO8859 ) c = win_to_dos[c];
    if ( !font->glyph[c].bitmap ) return 0;

    map = bitmap_clone( font->glyph[c].bitmap );
    if ( !map ) return 0;

    map->code = bitmap_next_code();

    if ( !map->ncpoints ) bitmap_add_cpoint( map, map->width / 2, map->height / 2 );
    bitmap_add_cpoint( map, font->glyph[c].xoffset, font->glyph[c].yoffset );
    bitmap_add_cpoint( map, font->glyph[c].xadvance, font->glyph[c].yadvance );

    grlib_add_map( 0, map );

    return map->code;
}

/* --------------------------------------------------------------------------- */
/**
 * @brief Replaces a character of a font with a copy of a map. Control points 1 and 2 of the map, if present, give the offset and the advance.
 * @param font Font number
 * @param glyph Character code, 0 to 255
 * @param file Library of the map; 0 for the system library
 * @param graph Code of the map
 * @return 0
 */
static int modmap_set_glyph( INSTANCE * my, intptr_t * params )
{
    FONT  * font = gr_font_get( params[0] );
    GRAPH * map  = bitmap_get( params[2], params[3] );
    unsigned char c = params[1];

    if ( !font ) return 0 ;
    if ( font->charset == /*CHARSET_CP850*/CHARSET_ISO8859 ) c = win_to_dos[c];

    if ( map )
    {
        if ( font->glyph[c].bitmap ) grlib_unload_map( 0, font->glyph[c].bitmap->code );
        font->glyph[c].bitmap = bitmap_clone( map );
        if ( font->glyph[c].bitmap )
        {
            font->glyph[c].bitmap->code = bitmap_next_code();

            if ( map->ncpoints >= 3 && map->cpoints )
            {
                font->glyph[c].xoffset = map->cpoints[1].x;
                font->glyph[c].yoffset = map->cpoints[1].y;
                font->glyph[c].xadvance = map->cpoints[2].x;
                font->glyph[c].yadvance = map->cpoints[2].y;
            }
            else
            {
                font->glyph[c].xoffset = 0;
                font->glyph[c].yoffset = 0;
                font->glyph[c].xadvance = map->width + map->width / 5 ;
                font->glyph[c].yadvance = map->height + map->height / 5 ;
                bitmap_add_cpoint( font->glyph[c].bitmap, 0, 0 ) ;
            }
            grlib_add_map( 0, font->glyph[c].bitmap );
        }
    }
    return 0;
}

/* --------------------------------------------------------------------------- */
/**
 * @brief Saves a font as an FNT file.
 * @param font Font number
 * @param filename Path of the file
 * @return 1, or 0 on error
 */
static int modmap_save_fnt( INSTANCE * my, intptr_t * params )
{
    int r = gr_font_save( params[0], ( char * )string_get( params[1] ) ) ;
    string_discard( params[1] ) ;
    return r ;
}

/* --------------------------------------------------------------------------- */
/**
 * @brief Loads an FPG file as a new library in the background and returns at once.
 * @param filename Path of the file
 * @param id Variable that receives the result: -2 while loading, then what the one-parameter form returns
 * @return 0
 */
static int modmap_bgload_fpg( INSTANCE * my, intptr_t * params )
{
    bgload( gr_load_fpg, params );
    return 0 ;
}

/**
 * @brief Loads a MAP file into the system library in the background and returns at once.
 * @param filename Path of the file
 * @param id Variable that receives the result: -2 while loading, then what the one-parameter form returns
 * @return 0
 */
static int modmap_bgload_map( INSTANCE * my, intptr_t * params )
{
    bgload( gr_load_map, params ) ;
    return 0 ;
}

/**
 * @brief Loads a PNG image into the system library in the background and returns at once.
 * @param filename Path of the file
 * @param id Variable that receives the result: -2 while loading, then what the one-parameter form returns
 * @return 0
 */
static int modmap_bgload_png( INSTANCE * my, intptr_t * params )
{
    bgload( gr_load_png, params ) ;
    return 0 ;
}

/**
 * @brief Loads a PCX image into the system library in the background and returns at once.
 * @param filename Path of the file
 * @param id Variable that receives the result: -2 while loading, then what the one-parameter form returns
 * @return 0
 */
static int modmap_bgload_pcx( INSTANCE * my, intptr_t * params )
{
    bgload( gr_load_pcx, params );
    return 0 ;
}

/**
 * @brief Loads a palette and makes it the system palette in the background and returns at once.
 * @param filename Path of the file
 * @param id Variable that receives the result: -2 while loading, then what the one-parameter form returns
 * @return 0
 */
static int modmap_bgload_pal( INSTANCE * my, intptr_t * params )
{
    bgload( gr_load_pal, params ) ;
    return 0 ;
}

/**
 * @brief Loads an FNT font in the background and returns at once.
 * @param filename Path of the file
 * @param id Variable that receives the result: -2 while loading, then what the one-parameter form returns
 * @return 0
 */
static int modmap_bgload_fnt( INSTANCE * my, intptr_t * params )
{
    bgload( gr_font_load, params );
    return 0 ;
}

/**
 * @brief Loads a BDF font in the background and returns at once.
 * @param filename Path of the file
 * @param id Variable that receives the result: -2 while loading, then what the one-parameter form returns
 * @return 0
 */
static int modmap_bgload_bdf( INSTANCE * my, intptr_t * params )
{
    bgload( gr_load_bdf, params ) ;
    return 0 ;
}

/* ----------------------------------------------------------------- */
/* exports                                                           */
/* ----------------------------------------------------------------- */

#include "mod_map_exports.h"

/* ----------------------------------------------------------------- */
