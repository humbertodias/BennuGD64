/*
 *  Copyright © 2006-2013 SplinterGU( Fenix/Bennugd )
 *  Copyright © 2002-2006 Fenix Team( Fenix )
 *  Copyright © 1999-2002 José Luis Cebrián Pagüe( Fenix )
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

#include "xstrings.h"

#include "libgrbase.h"
#include "libfont.h"
#include "libtext.h"

/* --------------------------------------------------------------------------- */
/* Funciones de visualización de textos */

/**
 * @brief Writes a text on the screen, at the depth in TEXT_Z. It stays until deleted.
 * @param font Font; 0 for the system font
 * @param x Horizontal position on the screen, in pixels
 * @param y Vertical position on the screen, in pixels
 * @param alignment Which point of the text goes at x, y: ALIGN_TOP_LEFT, ALIGN_TOP, ALIGN_TOP_RIGHT, ALIGN_CENTER_LEFT, ALIGN_CENTER, ALIGN_CENTER_RIGHT, ALIGN_BOTTOM_LEFT, ALIGN_BOTTOM or ALIGN_BOTTOM_RIGHT
 * @param text Text to write
 * @return Identifier of the text, 0 if there are too many texts
 */
static int modtext_write( INSTANCE * my, intptr_t * params )
{
    const char * text = string_get( params[4] );
    int r = text ? gr_text_new( params[0], params[1], params[2], params[3], text ) : 0 ;
    string_discard( params[4] );
    return r ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Writes a text on the screen, at a given depth. It stays until deleted.
 * @param font Font; 0 for the system font
 * @param x Horizontal position on the screen, in pixels
 * @param y Vertical position on the screen, in pixels
 * @param z Depth of the text among the screen objects
 * @param alignment Which point of the text goes at x, y: ALIGN_TOP_LEFT, ALIGN_TOP, ALIGN_TOP_RIGHT, ALIGN_CENTER_LEFT, ALIGN_CENTER, ALIGN_CENTER_RIGHT, ALIGN_BOTTOM_LEFT, ALIGN_BOTTOM or ALIGN_BOTTOM_RIGHT
 * @param text Text to write
 * @return Identifier of the text, 0 if there are too many texts
 */
static int modtext_write2( INSTANCE * my, intptr_t * params )
{
    const char * text = string_get( params[5] );
    int r = text ? gr_text_new2( params[0], params[1], params[2], params[3], params[4], text ) : 0 ;
    string_discard( params[5] );
    return r ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Draws a text into a new map of the system library (file 0), in the text color.
 * @param font Font; 0 for the system font
 * @param text Text to draw
 * @param alignment Where the center of the map goes: ALIGN_TOP_LEFT, ALIGN_TOP, ALIGN_TOP_RIGHT, ALIGN_CENTER_LEFT, ALIGN_CENTER, ALIGN_CENTER_RIGHT, ALIGN_BOTTOM_LEFT, ALIGN_BOTTOM or ALIGN_BOTTOM_RIGHT
 * @return Code of the map, 0 if the text is empty, the font does not exist or the map could not be made
 */
static int modtext_write_in_map( INSTANCE * my, intptr_t * params )
{
    const char * text = string_get( params[1] );
    GRAPH * gr ;
    if ( !text )
    {
        string_discard( params[1] );
        return 0 ;
    }
    gr = gr_text_bitmap( params[0], text, params[2] );
    string_discard( params[1] );
    if ( !gr ) return 0 ;
    return gr->code ;
}

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : __modtext_write_var
 *
 *  Creates a new text associated with a variable
 *
 *  FENIX LANG PARAMS:
 *      params[0] : fnt to use
 *      params[1] : X
 *      params[2] : Y
 *      params[3] : align
 *      params[4] : pointer
 *      params[5] : DCB_TYPE
 *
 *  FENIX RETURN VALUE:
 *     Text ID for the newly created text, 0 if there are too many texts,
 *     -1 for an unsupported type (including arrays that are not char arrays)
 *
 */

static int __modtext_write_var( int withz, INSTANCE * my, intptr_t * params )
{
    DCB_TYPEDEF * var ;
    int t = 0 ;

    if ( withz ) var =( DCB_TYPEDEF * )params[6];
    else var =( DCB_TYPEDEF * )params[5];

    switch( var->BaseType[0] )
    {
        case TYPE_FLOAT:
            t = TEXT_FLOAT;
            break;

        case TYPE_DWORD:
            t = TEXT_DWORD;
            break;

        case TYPE_WORD:
            t = TEXT_WORD;
            break;

        case TYPE_BYTE:
            t = TEXT_BYTE;
            break;

        case TYPE_STRING:
            t = TEXT_STRING;
            break;

        case TYPE_ARRAY:
            if ( var->BaseType[1] == TYPE_CHAR )
            {
                t = TEXT_CHARARRAY;
                break ;
            }
            return -1;

        case TYPE_SBYTE:
            t = TEXT_SBYTE;
            break;

        case TYPE_CHAR:
            t = TEXT_CHAR;
            break;

        case TYPE_SHORT:
            t = TEXT_SHORT;
            break;

        case TYPE_INT:
            t = TEXT_INT;
            break;

        case TYPE_POINTER:
            t = TEXT_POINTER;
            break;

        default:
            return -1;
            break;
    }

    if ( withz ) return gr_text_new_var2( params[0], params[1], params[2], params[3], params[4], ( void * )params[5], t );
    return gr_text_new_var( params[0], params[1], params[2], params[3], ( void * )params[4], t );
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Shows the value of a variable on the screen, at the depth in TEXT_Z, and keeps it up to date.
 * @param font Font; 0 for the system font
 * @param x Horizontal position on the screen, in pixels
 * @param y Vertical position on the screen, in pixels
 * @param alignment Which point of the text goes at x, y: ALIGN_TOP_LEFT, ALIGN_TOP, ALIGN_TOP_RIGHT, ALIGN_CENTER_LEFT, ALIGN_CENTER, ALIGN_CENTER_RIGHT, ALIGN_BOTTOM_LEFT, ALIGN_BOTTOM or ALIGN_BOTTOM_RIGHT
 * @param var Variable to show: an integer, float, byte, word, char, string, char array or pointer
 * @return Identifier of the text; 0 if there are too many texts, -1 for a variable of another type
 */
static int modtext_write_var( INSTANCE * my, intptr_t * params )
{
    return __modtext_write_var( 0, my, params );
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Shows the value of a variable on the screen, at a given depth, and keeps it up to date.
 * @param font Font; 0 for the system font
 * @param x Horizontal position on the screen, in pixels
 * @param y Vertical position on the screen, in pixels
 * @param z Depth of the text among the screen objects
 * @param alignment Which point of the text goes at x, y: ALIGN_TOP_LEFT, ALIGN_TOP, ALIGN_TOP_RIGHT, ALIGN_CENTER_LEFT, ALIGN_CENTER, ALIGN_CENTER_RIGHT, ALIGN_BOTTOM_LEFT, ALIGN_BOTTOM or ALIGN_BOTTOM_RIGHT
 * @param var Variable to show: an integer, float, byte, word, char, string, char array or pointer
 * @return Identifier of the text; 0 if there are too many texts, -1 for a variable of another type
 */
static int modtext_write_var2( INSTANCE * my, intptr_t * params )
{
    return __modtext_write_var( 1, my, params );
}

/* --------------------------------------------------------------------------- */
/*
 *  Same as modtext_write_var, but param[5] not given and always set to VAR_STRING
 */

/**
 * @brief Shows a string variable on the screen, at the depth in TEXT_Z, and keeps it up to date.
 * @param font Font; 0 for the system font
 * @param x Horizontal position on the screen, in pixels
 * @param y Vertical position on the screen, in pixels
 * @param alignment Which point of the text goes at x, y: ALIGN_TOP_LEFT, ALIGN_TOP, ALIGN_TOP_RIGHT, ALIGN_CENTER_LEFT, ALIGN_CENTER, ALIGN_CENTER_RIGHT, ALIGN_BOTTOM_LEFT, ALIGN_BOTTOM or ALIGN_BOTTOM_RIGHT
 * @param var Address of the string variable, such as &name
 * @return Identifier of the text, 0 if there are too many texts
 */
static int modtext_write_string( INSTANCE * my, intptr_t * params )
{
    return gr_text_new_var( params[0], params[1], params[2], params[3], ( void * )params[4], TEXT_STRING );
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Shows a string variable on the screen, at a given depth, and keeps it up to date.
 * @param font Font; 0 for the system font
 * @param x Horizontal position on the screen, in pixels
 * @param y Vertical position on the screen, in pixels
 * @param z Depth of the text among the screen objects
 * @param alignment Which point of the text goes at x, y: ALIGN_TOP_LEFT, ALIGN_TOP, ALIGN_TOP_RIGHT, ALIGN_CENTER_LEFT, ALIGN_CENTER, ALIGN_CENTER_RIGHT, ALIGN_BOTTOM_LEFT, ALIGN_BOTTOM or ALIGN_BOTTOM_RIGHT
 * @param var Address of the string variable, such as &name
 * @return Identifier of the text, 0 if there are too many texts
 */
static int modtext_write_string2( INSTANCE * my, intptr_t * params )
{
    return gr_text_new_var2( params[0], params[1], params[2], params[3], params[4], ( void * )params[5], TEXT_STRING );
}

/* --------------------------------------------------------------------------- */
/*
 *  Same as modtext_write_var, but param[5] not given and always set to VAR_INT
 */

/**
 * @brief Shows an integer variable on the screen, at the depth in TEXT_Z, and keeps it up to date.
 * @param font Font; 0 for the system font
 * @param x Horizontal position on the screen, in pixels
 * @param y Vertical position on the screen, in pixels
 * @param alignment Which point of the text goes at x, y: ALIGN_TOP_LEFT, ALIGN_TOP, ALIGN_TOP_RIGHT, ALIGN_CENTER_LEFT, ALIGN_CENTER, ALIGN_CENTER_RIGHT, ALIGN_BOTTOM_LEFT, ALIGN_BOTTOM or ALIGN_BOTTOM_RIGHT
 * @param var Address of the integer variable, such as &score
 * @return Identifier of the text, 0 if there are too many texts
 */
static int modtext_write_int( INSTANCE * my, intptr_t * params )
{
    return gr_text_new_var( params[0], params[1], params[2], params[3], ( void * )params[4], TEXT_INT );
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Shows an integer variable on the screen, at a given depth, and keeps it up to date.
 * @param font Font; 0 for the system font
 * @param x Horizontal position on the screen, in pixels
 * @param y Vertical position on the screen, in pixels
 * @param z Depth of the text among the screen objects
 * @param alignment Which point of the text goes at x, y: ALIGN_TOP_LEFT, ALIGN_TOP, ALIGN_TOP_RIGHT, ALIGN_CENTER_LEFT, ALIGN_CENTER, ALIGN_CENTER_RIGHT, ALIGN_BOTTOM_LEFT, ALIGN_BOTTOM or ALIGN_BOTTOM_RIGHT
 * @param var Address of the integer variable, such as &score
 * @return Identifier of the text, 0 if there are too many texts
 */
static int modtext_write_int2( INSTANCE * my, intptr_t * params )
{
    return gr_text_new_var2( params[0], params[1], params[2], params[3], params[4], ( void * )params[5], TEXT_INT );
}

/* --------------------------------------------------------------------------- */
/*
 *  Same as modtext_write_var, but param[5] not given and always set to VAR_FLOAT
 */

/**
 * @brief Shows a float variable on the screen, at the depth in TEXT_Z, and keeps it up to date. Trailing zeros of the decimals are left out.
 * @param font Font; 0 for the system font
 * @param x Horizontal position on the screen, in pixels
 * @param y Vertical position on the screen, in pixels
 * @param alignment Which point of the text goes at x, y: ALIGN_TOP_LEFT, ALIGN_TOP, ALIGN_TOP_RIGHT, ALIGN_CENTER_LEFT, ALIGN_CENTER, ALIGN_CENTER_RIGHT, ALIGN_BOTTOM_LEFT, ALIGN_BOTTOM or ALIGN_BOTTOM_RIGHT
 * @param var Address of the float variable, such as &speed
 * @return Identifier of the text, 0 if there are too many texts
 */
static int modtext_write_float( INSTANCE * my, intptr_t * params )
{
    return gr_text_new_var( params[0], params[1], params[2], params[3], ( void * )params[4], TEXT_FLOAT );
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Shows a float variable on the screen, at a given depth, and keeps it up to date. Trailing zeros of the decimals are left out.
 * @param font Font; 0 for the system font
 * @param x Horizontal position on the screen, in pixels
 * @param y Vertical position on the screen, in pixels
 * @param z Depth of the text among the screen objects
 * @param alignment Which point of the text goes at x, y: ALIGN_TOP_LEFT, ALIGN_TOP, ALIGN_TOP_RIGHT, ALIGN_CENTER_LEFT, ALIGN_CENTER, ALIGN_CENTER_RIGHT, ALIGN_BOTTOM_LEFT, ALIGN_BOTTOM or ALIGN_BOTTOM_RIGHT
 * @param var Address of the float variable, such as &speed
 * @return Identifier of the text, 0 if there are too many texts
 */
static int modtext_write_float2( INSTANCE * my, intptr_t * params )
{
    return gr_text_new_var2( params[0], params[1], params[2], params[3], params[4], ( void * )params[5], TEXT_FLOAT );
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Moves a text on the screen. An identifier that is not in use is ignored.
 * @param text Identifier of the text
 * @param x New horizontal position, in pixels
 * @param y New vertical position, in pixels
 * @return 1
 */
static int modtext_move_text( INSTANCE * my, intptr_t * params )
{
    gr_text_move( params[0], params[1], params[2] );
    return 1;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Moves a text on the screen and changes its depth. An identifier that is not in use is ignored.
 * @param text Identifier of the text
 * @param x New horizontal position, in pixels
 * @param y New vertical position, in pixels
 * @param z New depth among the screen objects
 * @return 1
 */
static int modtext_move_text2( INSTANCE * my, intptr_t * params )
{
    gr_text_move2( params[0], params[1], params[2], params[3] );
    return 1;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Deletes a text from the screen.
 * @param text Identifier of the text, or ALL_TEXT (0) to delete all texts
 * @return 1
 */
static int modtext_delete_text( INSTANCE * my, intptr_t * params )
{
    gr_text_destroy( params[0] );
    return 1;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief The height of a text written in a font, from the top of its highest glyph to the bottom of its lowest one.
 * @param font Font; 0 for the system font
 * @param text Text to measure
 * @return Height in pixels, 0 if the text is empty or the font does not exist
 */
static int modtext_text_height( INSTANCE * my, intptr_t * params )
{
    const char * str = string_get( params[1] );
    int result = gr_text_height( params[0], ( const unsigned char * ) str );
    string_discard( params[1] );
    return result ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief The width of a text written in a font: the sum of the advances of its characters.
 * @param font Font; 0 for the system font
 * @param text Text to measure
 * @return Width in pixels, 0 if the text is empty or the font does not exist
 */
static int modtext_text_width( INSTANCE * my, intptr_t * params )
{
    const char * str = string_get( params[1] );
    int result = gr_text_width( params[0], ( const unsigned char * ) str );
    string_discard( params[1] );
    return result ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Sets the color of the texts written from now on and of WRITE_IN_MAP. Texts already on the screen keep theirs.
 * @param color Color, as RGB() gives it for the screen depth (a palette index in 8 bits)
 * @return 1
 */
static int modtext_set_text_color( INSTANCE * my, intptr_t * params )
{
    gr_text_setcolor( params[0] );
    return 1 ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Changes the color of a text on the screen. An identifier that is not in use is ignored.
 * @param text Identifier of the text
 * @param color Color, as RGB() gives it for the screen depth (a palette index in 8 bits)
 * @return 1
 */
static int modtext_set_text_color2( INSTANCE * my, intptr_t * params )
{
    gr_text_setcolor2( params[0], params[1] );
    return 1 ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief The color given to new texts.
 * @return The color for the screen depth; in 8 bits, -1 until a color is set (white is used)
 */
static int modtext_get_text_color( INSTANCE * my, intptr_t * params )
{
    return( gr_text_getcolor() );
}

/* --------------------------------------------------------------------------- */

/**
 * @brief The color of a text on the screen.
 * @param text Identifier of the text
 * @return The color for the screen depth, 0 if the identifier is not in use
 */
static int modtext_get_text_color2( INSTANCE * my, intptr_t * params )
{
    return( gr_text_getcolor2( params[0] ) );
}

/* --------------------------------------------------------------------------- */
/* exports                                                                     */
/* --------------------------------------------------------------------------- */

#include "mod_text_exports.h"

/* --------------------------------------------------------------------------- */
