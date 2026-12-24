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

#include <string.h>

#include <math.h>
#include <stdlib.h>

#include "bgddl.h"
#include "dlvaracc.h"

#include "libgrbase.h"
#include "libblit.h"
#include "librender.h"
#include "libdraw.h"
#include "bgd_handles.h"

/* --------------------------------------------------------------------------- */

/* Dibujo de primitivas */
#define DRAWOBJ_LINE        1
#define DRAWOBJ_RECT        2
#define DRAWOBJ_BOX         3
#define DRAWOBJ_CIRCLE      4
#define DRAWOBJ_FCIRCLE     5
#define DRAWOBJ_CURVE       6

typedef struct _drawing_object
{
    int type;
    int x1;
    int y1;
    int x2;
    int y2;
    int x3;
    int y3;
    int x4;
    int y4;
    int level;

    /* Private */
    int color8;
    int color16;
    int color32;
    int id;       /* render object id */
    int handle;   /* opaque id returned to script (LP64-safe) */

    struct _drawing_object * prev;
    struct _drawing_object * next;
}
DRAWING_OBJECT;

/* --------------------------------------------------------------------------- */

static DRAWING_OBJECT * drawing_objects = NULL;

static GRAPH * drawing_graph = NULL;
static int drawing_z = -512 ;

/* --------------------------------------------------------------------------- */

/*
 *  FUNCTION : _moddraw_object_info
 *
 *  Internal function used to return information about a primitive object
 *
 *  PARAMS :
 *      dr          Drawing object
 *      bbox        Pointer to a REGION to be filled with the bounding box
 *
 *  RETURN VALUE :
 *      1 if the primitive changed since last frame
 *
 */

static int _moddraw_object_info( void * what, REGION * clip, int * z, int * drawme )
{
    DRAWING_OBJECT * dr = (DRAWING_OBJECT *)what ;
    REGION newclip;
    int minx, miny, maxx, maxy;

    * drawme = 1;

    switch ( dr->type )
    {
        case DRAWOBJ_CIRCLE:
        case DRAWOBJ_FCIRCLE:
            newclip.x = dr->x1 - dr->x2;
            newclip.y = dr->y1 - dr->x2;
            newclip.x2 = dr->x1 + dr->x2;
            newclip.y2 = dr->y1 + dr->x2;
            break;

        case DRAWOBJ_CURVE:
            newclip.x = dr->x1;
            newclip.y = dr->y1;
            newclip.x2 = dr->x4;
            newclip.y2 = dr->y4;
            break;

        default:
            newclip.x = dr->x1;
            newclip.y = dr->y1;
            newclip.x2 = dr->x2;
            newclip.y2 = dr->y2;
            break;
    }

    minx = newclip.x;
    miny = newclip.y;
    maxx = newclip.x2;
    maxy = newclip.y2;

    if ( minx > maxx )
    {
        minx = newclip.x2;
        maxx = newclip.x;
    }

    if ( miny > maxy )
    {
        miny = newclip.y2;
        maxy = newclip.y;
    }

    newclip.x = minx;
    newclip.y = miny;
    newclip.x2 = maxx;
    newclip.y2 = maxy;

    if (
        newclip.x != clip->x || newclip.y != clip->y ||
        newclip.x2 != clip->x2 || newclip.y2 != clip->y2 )
    {
        * clip = newclip;
        return 0;
    }

    return 1;
}

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : _moddraw_object_draw
 *
 *  Internal function used to draw a primitive object
 *
 *  PARAMS :
 *      dr          Drawing object
 *
 *  RETURN VALUE :
 *      None
 *
 */

static void _moddraw_object_draw( void * what, REGION * clip )
{
    DRAWING_OBJECT * dr = (DRAWING_OBJECT *)what ;
    int b8 = pixel_color8;
    int b16 = pixel_color16;
    int b32 = pixel_color32;

    pixel_color8 = dr->color8;
    pixel_color16 = dr->color16;
    pixel_color32 = dr->color32;

    if ( pixel_alpha != 255 ) gr_setalpha( pixel_alpha );

    switch ( dr->type )
    {
        case DRAWOBJ_LINE:
            draw_line( scrbitmap, clip, dr->x1, dr->y1, dr->x2 - dr->x1, dr->y2 - dr->y1 );
            break;

        case DRAWOBJ_RECT:
            draw_rectangle( scrbitmap, clip, dr->x1, dr->y1, dr->x2 - dr->x1, dr->y2 - dr->y1 ) ;
            break;

        case DRAWOBJ_BOX:
            draw_box( scrbitmap, clip, dr->x1, dr->y1, dr->x2 - dr->x1, dr->y2 - dr->y1 ) ;
            break;

        case DRAWOBJ_CIRCLE:
            draw_circle( scrbitmap, clip, dr->x1, dr->y1, dr->x2 );
            break;

        case DRAWOBJ_FCIRCLE:
            draw_fcircle( scrbitmap, clip, dr->x1, dr->y1, dr->x2 );
            break;

        case DRAWOBJ_CURVE:
            draw_bezier( scrbitmap, clip, dr->x1, dr->y1, dr->x2, dr->y2,  dr->x3,  dr->y3,  dr->x4,  dr->y4,  dr->level );
            break;
    }

    pixel_color8 = b8;
    pixel_color16 = b16;
    pixel_color32 = b32;
}

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : _moddraw_object_new
 *
 *  Create a new on-screen drawing object
 *
 *  PARAMS :
 *      drawing         Object type and coordinates
 *      z               Z Coordinate
 *
 *  RETURN VALUE :
 *      An integer identifier, representing the new object, or -1 if error
 *
 */

static int _moddraw_object_new( DRAWING_OBJECT * dr, int z )
{
    if ( !dr ) return -1;

    /* Fill the struct and register the new object */

    dr->prev = NULL;
    dr->next = drawing_objects;
    dr->color8 = pixel_color8;
    dr->color16 = pixel_color16;
    dr->color32 = pixel_color32;

    dr->id = gr_new_object( z, _moddraw_object_info, _moddraw_object_draw, dr );
    if ( !dr->id )
    {
        free( dr );
        return -1;
    }

    dr->handle = bgd_handle_put( dr );
    if ( !dr->handle )
    {
        gr_destroy_object( dr->id );
        free( dr );
        return -1;
    }

    if ( drawing_objects ) drawing_objects->prev = dr ;
    drawing_objects = dr;

    return dr->handle;
}

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : _moddraw_object_destroy
 *
 *  Destroy a new on-screen drawing object
 *
 *  PARAMS :
 *      id              Object id returned by _moddraw_object_new
 *                      or 0 to destroy every object
 *
 *  RETURN VALUE :
 *      None
 *
 */

static void _moddraw_object_destroy( int id )
{
    DRAWING_OBJECT * dr, * next;
    int destroyall = 0;

    if ( !id )
    {
        dr = drawing_objects;
        destroyall = 1;
    }
    else
    {
        dr = ( DRAWING_OBJECT * ) bgd_handle_get( id );
        if ( !dr ) return;
    }

    while ( dr )
    {
        next = dr->next;

        if ( dr->next ) dr->next->prev = dr->prev;
        if ( dr->prev ) dr->prev->next = dr->next;

        gr_destroy_object( dr->id );
        bgd_handle_free( dr->handle );

        if ( drawing_objects == dr ) drawing_objects = dr->next;

        free( dr );

        if ( !destroyall ) break;

        dr = next;
    }
}

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : _moddraw_object_move
 *
 *  Move an on-screen drawing object to a new coordinates,
 *  relative to the first point in the primitive
 *
 *  PARAMS :
 *      id              Object id returned by _moddraw_object_new
 *      x, y            New coordinates
 *
 *  RETURN VALUE :
 *      None
 *
 */

static void _moddraw_object_move( int id, int x, int y )
{
    DRAWING_OBJECT * dr = ( DRAWING_OBJECT * ) bgd_handle_get( id );

    if ( dr )
    {
        int incx = x - dr->x1;
        int incy = y - dr->y1;

        dr->x1 += incx;
        dr->y1 += incy;

        if ( dr->type == DRAWOBJ_CIRCLE || dr->type == DRAWOBJ_FCIRCLE ) return ;

        dr->x2 += incx;
        dr->y2 += incy;
        dr->x3 += incx;
        dr->y3 += incy;
        dr->x4 += incx;
        dr->y4 += incy;
    }
}

/* --------------------------------------------------------------------------- */
/* Exportable functions                                                        */

/**
 * @brief Makes the drawing functions draw on a map instead of the screen.
 * If the map does not exist, they draw on the screen again, as persistent drawings.
 * @param file Library of the map; 0 for the system library
 * @param graph Code of the map; with file 0, 0 is the background
 * @return 1
 */
static int moddraw_drawing_map( INSTANCE * my, intptr_t * params )
{
    drawing_graph = bitmap_get( params[ 0 ], params[ 1 ] ) ;
    return 1 ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Makes the drawing functions draw on the screen, as persistent drawings at a depth.
 * @param z Depth of the drawings created from now on; lower values are drawn on top. The default is -512
 * @return 1
 */
static int moddraw_drawing_at( INSTANCE * my, intptr_t * params )
{
    drawing_graph = NULL;
    drawing_z = params[ 0 ];
    return 1 ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Sets the dash pattern of lines and outlines. Persistent drawings use the pattern current when they are drawn.
 * @param pattern 32 bits used in turn, one per pixel: 1 draws the pixel, 0 skips it. The default, -1 (all bits set), draws solid lines
 * @return 1
 */
static int moddraw_drawing_stipple( INSTANCE * my, intptr_t * params )
{
    drawing_stipple = params[ 0 ];
    return 1;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Deletes a persistent drawing from the screen.
 * @param id Identifier returned by a drawing function, or 0 to delete every drawing
 * @return 1
 */
static int moddraw_delete_drawing( INSTANCE * my, intptr_t * params )
{
    _moddraw_object_destroy( params[ 0 ] );
    return 1;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Moves a persistent drawing so that its first point, or the center of a circle, is at a position.
 * The other points move by the same amount. Nothing happens if the drawing does not exist.
 * @param id Identifier returned by a drawing function
 * @param x New horizontal position, in pixels
 * @param y New vertical position, in pixels
 * @return 1
 */
static int moddraw_move_drawing( INSTANCE * my, intptr_t * params )
{
    _moddraw_object_move( params[ 0 ], params[ 1 ], params[ 2 ] );
    return 1;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Sets the color of the drawing functions. Persistent drawings keep the color set when they are created.
 * @param color Color, a palette index at 8 bits
 * @return 1
 */
static int moddraw_drawing_color( INSTANCE * my, intptr_t * params )
{
    gr_setcolor( params[ 0 ] );
    return 1 ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Sets the opacity of the drawing functions. Persistent drawings use the value current when they are drawn, not when they were created.
 * @param alpha Opacity, 0 (transparent) to 255 (opaque); only the low 8 bits are used
 * @return 1
 */
static int moddraw_drawing_alpha( INSTANCE * my, intptr_t * params )
{
    gr_setalpha( params[ 0 ] );
    return 1;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Draws a filled rectangle. On the screen it creates a persistent drawing, which stays until DELETE_DRAW.
 * @param x1 Horizontal position of a corner, in pixels
 * @param y1 Vertical position of a corner, in pixels
 * @param x2 Horizontal position of the opposite corner, in pixels
 * @param y2 Vertical position of the opposite corner, in pixels
 * @return Identifier of the drawing on the screen, or -1 on error; 1 on a map
 */
static int moddraw_box( INSTANCE * my, intptr_t * params )
{
    if ( !drawing_graph )
    {
        DRAWING_OBJECT * dr = malloc( sizeof( DRAWING_OBJECT ) );

        if ( !dr ) return -1 ;

        dr->type = DRAWOBJ_BOX;
        dr->x1 = params[ 0 ];
        dr->y1 = params[ 1 ];
        dr->x2 = params[ 2 ];
        dr->y2 = params[ 3 ];
        return _moddraw_object_new( dr, drawing_z );
    }

    draw_box( drawing_graph, 0, params[ 0 ], params[ 1 ], params[ 2 ] - params[ 0 ], params[ 3 ] - params[ 1 ] ) ;
    return 1 ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Draws the outline of a rectangle. On the screen it creates a persistent drawing, which stays until DELETE_DRAW.
 * @param x1 Horizontal position of a corner, in pixels
 * @param y1 Vertical position of a corner, in pixels
 * @param x2 Horizontal position of the opposite corner, in pixels
 * @param y2 Vertical position of the opposite corner, in pixels
 * @return Identifier of the drawing on the screen, or -1 on error; 1 on a map
 */
static int moddraw_rect( INSTANCE * my, intptr_t * params )
{
    if ( !drawing_graph )
    {
        DRAWING_OBJECT * dr = malloc( sizeof( DRAWING_OBJECT ) );

        if ( !dr ) return -1 ;

        dr->type = DRAWOBJ_RECT;
        dr->x1 = params[ 0 ];
        dr->y1 = params[ 1 ];
        dr->x2 = params[ 2 ];
        dr->y2 = params[ 3 ];
        return _moddraw_object_new( dr, drawing_z );
    }

    draw_rectangle( drawing_graph, 0, params[ 0 ], params[ 1 ], params[ 2 ] - params[ 0 ], params[ 3 ] - params[ 1 ] ) ;
    return 1 ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Draws a line. On the screen it creates a persistent drawing, which stays until DELETE_DRAW.
 * @param x1 Horizontal position of the start, in pixels
 * @param y1 Vertical position of the start, in pixels
 * @param x2 Horizontal position of the end, in pixels
 * @param y2 Vertical position of the end, in pixels
 * @return Identifier of the drawing on the screen, or -1 on error; 1 on a map
 */
static int moddraw_line( INSTANCE * my, intptr_t * params )
{
    if ( !drawing_graph )
    {
        DRAWING_OBJECT * dr = malloc( sizeof( DRAWING_OBJECT ) );

        if ( !dr ) return -1 ;

        dr->type = DRAWOBJ_LINE;
        dr->x1 = params[ 0 ];
        dr->y1 = params[ 1 ];
        dr->x2 = params[ 2 ];
        dr->y2 = params[ 3 ];
        return _moddraw_object_new( dr, drawing_z );
    }

    draw_line( drawing_graph, 0, params[ 0 ], params[ 1 ], params[ 2 ] - params[ 0 ], params[ 3 ] - params[ 1 ] );
    return 1 ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Draws the outline of a circle. On the screen it creates a persistent drawing, which stays until DELETE_DRAW.
 * @param x Horizontal position of the center, in pixels
 * @param y Vertical position of the center, in pixels
 * @param radius Radius, in pixels
 * @return Identifier of the drawing on the screen, or -1 on error; 1 on a map
 */
static int moddraw_circle( INSTANCE * my, intptr_t * params )
{
    if ( !drawing_graph )
    {
        DRAWING_OBJECT * dr = malloc( sizeof( DRAWING_OBJECT ) );

        if ( !dr ) return -1 ;

        dr->type = DRAWOBJ_CIRCLE;
        dr->x1 = params[ 0 ];
        dr->y1 = params[ 1 ];
        dr->x2 = params[ 2 ];
        return _moddraw_object_new( dr, drawing_z );
    }

    draw_circle( drawing_graph, 0, params[ 0 ], params[ 1 ], params[ 2 ] ) ;
    return 1 ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Draws a filled circle. On the screen it creates a persistent drawing, which stays until DELETE_DRAW.
 * @param x Horizontal position of the center, in pixels
 * @param y Vertical position of the center, in pixels
 * @param radius Radius, in pixels
 * @return Identifier of the drawing on the screen, or -1 on error; 1 on a map
 */
static int moddraw_fcircle( INSTANCE * my, intptr_t * params )
{
    if ( !drawing_graph )
    {
        DRAWING_OBJECT * dr = malloc( sizeof( DRAWING_OBJECT ) );

        if ( !dr ) return -1 ;

        dr->type = DRAWOBJ_FCIRCLE;
        dr->x1 = params[ 0 ];
        dr->y1 = params[ 1 ];
        dr->x2 = params[ 2 ];
        return _moddraw_object_new( dr, drawing_z );
    }

    draw_fcircle( drawing_graph, 0, params[ 0 ], params[ 1 ], params[ 2 ] ) ;
    return 1 ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Draws a cubic Bezier curve from the first point to the fourth, pulled towards the second and third.
 * On the screen it creates a persistent drawing, which stays until DELETE_DRAW.
 * @param x1 Horizontal position of the start, in pixels
 * @param y1 Vertical position of the start, in pixels
 * @param x2 Horizontal position of the first control point, in pixels
 * @param y2 Vertical position of the first control point, in pixels
 * @param x3 Horizontal position of the second control point, in pixels
 * @param y3 Vertical position of the second control point, in pixels
 * @param x4 Horizontal position of the end, in pixels
 * @param y4 Vertical position of the end, in pixels
 * @param smoothness Smoothness, 1 to 15: the curve is made of 2 to the power of this many line segments
 * @return Identifier of the drawing on the screen, or -1 on error; 1 on a map
 */
static int moddraw_bezier( INSTANCE * my, intptr_t * params )
{
    if ( !drawing_graph )
    {
        DRAWING_OBJECT * dr = malloc( sizeof( DRAWING_OBJECT ) );

        if ( !dr ) return -1 ;

        dr->type = DRAWOBJ_CURVE;
        dr->x1 = params[ 0 ];
        dr->y1 = params[ 1 ];
        dr->x2 = params[ 2 ];
        dr->y2 = params[ 3 ];
        dr->x3 = params[ 4 ];
        dr->y3 = params[ 5 ];
        dr->x4 = params[ 6 ];
        dr->y4 = params[ 7 ];
        dr->level = params[ 8 ];
        return _moddraw_object_new( dr, drawing_z );
    }

    draw_bezier( drawing_graph, 0, params[ 0 ], params[ 1 ], params[ 2 ], params[ 3 ], params[ 4 ], params[ 5 ], params[ 6 ], params[ 7 ], params[ 8 ] );
    return 1;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief The color of a pixel of the background (map 0 of file 0).
 * @param x Horizontal position, in pixels
 * @param y Vertical position, in pixels
 * @return The color, a palette index at 8 bits; -1 if the position is outside the background or there is no background
 */
static int moddraw_get_pixel( INSTANCE * my, intptr_t * params )
{
    return gr_get_pixel( background, params[ 0 ], params[ 1 ] ) ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Sets a pixel of the background (map 0 of file 0). Positions outside it are ignored.
 * @param x Horizontal position, in pixels
 * @param y Vertical position, in pixels
 * @param color Color, a palette index at 8 bits
 * @return 1
 */
static int moddraw_put_pixel( INSTANCE * my, intptr_t * params )
{
    gr_put_pixel( background, params[ 0 ], params[ 1 ], params[ 2 ] ) ;
    return 1 ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief The color of a pixel of a map.
 * @param file Library of the map; 0 for the system library
 * @param graph Code of the map; with file 0, 0 is the background
 * @param x Horizontal position, in pixels
 * @param y Vertical position, in pixels
 * @return The color, a palette index at 8 bits and 0 or 1 at 1 bit; -1 if the map does not exist or the position is outside it
 */
static int moddraw_map_get_pixel( INSTANCE * my, intptr_t * params )
{
    GRAPH * map = bitmap_get( params[ 0 ], params[ 1 ] ) ;
    if ( !map ) return -1;
    return gr_get_pixel( map, params[ 2 ], params[ 3 ] ) ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Sets a pixel of a map. Positions outside the map are ignored.
 * @param file Library of the map; 0 for the system library
 * @param graph Code of the map; with file 0, 0 is the background
 * @param x Horizontal position, in pixels
 * @param y Vertical position, in pixels
 * @param color Color, a palette index at 8 bits
 * @return 1, or 0 if the map does not exist
 */
static int moddraw_map_put_pixel( INSTANCE * my, intptr_t * params )
{
    GRAPH * map = bitmap_get( params[ 0 ], params[ 1 ] ) ;
    if ( !map ) return 0 ;
    gr_put_pixel( map, params[ 2 ], params[ 3 ], params[ 4 ] ) ;
    return 1 ;
}

/* ----------------------------------------------------------------- */
/* exports                                                           */
/* ----------------------------------------------------------------- */

#include "mod_draw_exports.h"

/* ----------------------------------------------------------------- */
