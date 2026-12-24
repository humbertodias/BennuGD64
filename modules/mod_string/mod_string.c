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

#include "files.h"
#include "xstrings.h"

/* STRINGS */

/**
 * @brief The length of a string, in bytes.
 * @param text Text
 * @return Number of bytes
 */
static int modstring_strlen( INSTANCE * my, intptr_t * params )
{
    const char * str = string_get( params[0] ) ;
    int r = str ? strlen( str ) : 0 ;
    string_discard( params[0] ) ;
    return r ;
}

/**
 * @brief A copy of a string in upper case.
 * @param text Text
 * @return The text in upper case
 */
static int modstring_strupper( INSTANCE * my, intptr_t * params )
{
    int r = string_ucase( params[0] ) ;
    string_discard( params[0] ) ;
    string_use( r ) ;
    return r ;
}

/**
 * @brief A copy of a string in lower case.
 * @param text Text
 * @return The text in lower case
 */
static int modstring_strlower( INSTANCE * my, intptr_t * params )
{
    int r = string_lcase( params[0] ) ;
    string_discard( params[0] ) ;
    string_use( r ) ;
    return r ;
}

/**
 * @brief Compares two strings, ignoring case.
 * @param text1 First text
 * @param text2 Second text
 * @return 0 if they are equal, less than 0 if the first comes before the second, greater than 0 if after
 */
static int modstring_strcasecmp( INSTANCE * my, intptr_t * params )
{
    int r = string_casecmp( params[0], params[1] ) ;
    string_discard( params[0] ) ;
    string_discard( params[1] ) ;
    return r ;
}

/**
 * @brief Part of a string.
 * @param text Text
 * @param first Position of the first character, from 0; a negative one counts from the end, -1 being the last character
 * @param count Number of characters; a negative one takes up to the end and leaves out that many characters
 * @return The part; an empty string if first is beyond the text
 */
static int modstring_substr( INSTANCE * my, intptr_t * params )
{
    int r = string_substr( params[0], params[1], ( params[2] < 0 ) ? ( params[2] - 1 ) : params[2] ) ;
    string_discard( params[0] ) ;
    string_use( r ) ;
    return r ;
}

/**
 * @brief Part of a string, up to its end.
 * @param text Text
 * @param first Position of the first character, from 0; a negative one counts from the end, -1 being the last character
 * @return The part; an empty string if first is beyond the text
 */
static int modstring_substr2( INSTANCE * my, intptr_t * params )
{
    int r = string_substr( params[0], params[1], -1 ) ;
    string_discard( params[0] ) ;
    string_use( r ) ;
    return r ;
}

/**
 * @brief Where a text first appears in a string.
 * @param text Text to search
 * @param search Text to find
 * @return Position, from 0, or -1 if it is not found
 */
static int modstring_strfind( INSTANCE * my, intptr_t * params )
{
    int r = string_find( params[0], params[1], 0 ) ;
    string_discard( params[0] ) ;
    string_discard( params[1] ) ;
    return r ;
}

/**
 * @brief Where a text first appears in a string, from a position on.
 * @param text Text to search
 * @param search Text to find
 * @param first Position to start from, from 0; a negative one counts from the end
 * @return Position in the whole text, from 0, or -1 if it is not found
 */
static int modstring_strfindSSI( INSTANCE * my, intptr_t * params )
{
    int r = string_find( params[0], params[1], params[2] ) ;
    string_discard( params[0] ) ;
    string_discard( params[1] ) ;
    return r ;
}

/**
 * @brief A string padded with spaces on the left up to a length. A longer string is kept whole.
 * @param text Text
 * @param length Length to reach
 * @return The padded text
 */
static int modstring_lpad( INSTANCE * my, intptr_t * params )
{
    int r = string_pad( params[0], params[1], 0 );
    string_discard( params[0] );
    string_use( r );
    return r;
}

/**
 * @brief A string padded with spaces on the right up to a length. A longer string is kept whole.
 * @param text Text
 * @param length Length to reach
 * @return The padded text
 */
static int modstring_rpad( INSTANCE * my, intptr_t * params )
{
    int r = string_pad( params[0], params[1], 1 );
    string_discard( params[0] );
    string_use( r );
    return r;
}

/**
 * @brief An integer as text.
 * @param value Number
 * @return The number in decimal
 */
static int modstring_itos( INSTANCE * my, intptr_t * params )
{
    int r = string_itoa( params[0] ) ;
    string_use( r ) ;
    return r ;
}

/**
 * @brief A float as text, with up to 6 decimals and no trailing zeros.
 * @param value Number
 * @return The number, such as "1.5"
 */
static int modstring_ftos( INSTANCE * my, intptr_t * params )
{
    int r = string_ftoa( *( float * ) & params[0] ) ;
    string_use( r ) ;
    return r ;
}

/**
 * @brief The integer at the start of a string. Leading spaces are skipped and reading stops at the first character that is not part of the number.
 * @param text Text
 * @return The number, or 0 if there is none
 */
static int modstring_stoi( INSTANCE * my, intptr_t * params )
{
    const char * str = string_get( params[0] ) ;
    int r = str ? atoi( str ) : 0 ;
    string_discard( params[0] ) ;
    return r ;
}

/**
 * @brief The float at the start of a string. Leading spaces are skipped and reading stops at the first character that is not part of the number.
 * @param text Text
 * @return The number, or 0 if there is none
 */
static int modstring_stof( INSTANCE * my, intptr_t * params )
{
    const char * str = string_get( params[0] ) ;
    float res = ( float )( str ? atof( str ) : 0 );
    string_discard( params[0] ) ;
    return *(( int * )&res ) ;
}

/**
 * @brief The code of the first character of a string.
 * @param text Text
 * @return Character code, 0 to 255; 0 for an empty string
 */
static int modstring_asc( INSTANCE * my, intptr_t * params )
{
    const unsigned char * str = ( unsigned char * ) string_get( params[0] ) ;
    int r = str ? *str : '\0' ;
    string_discard( params[0] ) ;
    return r ;
}

/**
 * @brief A one-character string.
 * @param code Character code, 0 to 255
 * @return The character; an empty string for 0
 */
static int modstring_chr( INSTANCE * my, intptr_t * params )
{
    unsigned char buffer[2] = " " ; int r ;
    buffer[0] = ( unsigned char ) params[0] ;
    r = string_new( ( char * ) buffer ) ;
    string_use( r ) ;
    return r ;
}

/**
 * @brief A string without the spaces, tabs and line breaks at its start and end.
 * @param text Text
 * @return The trimmed text
 */
static int modstring_trim( INSTANCE * my, intptr_t * params )
{
    int r = string_strip( params[0] ) ;
    string_discard( params[0] ) ;
    string_use( r ) ;
    return r;
}

#if !defined(WIN32) || defined(TARGET_XBOX) || defined(__XBOX__) || defined(NXDK)
static char * strrev( char * str )
{
    char *start = str;
    char *left = str;
    char ch;

    while ( *str++ ); str -= 2;

    while ( left < str )
    {
        ch = *left;
        *left++ = *str;
        *str-- = ch;
    }

    return( start );
}
#endif

/**
 * @brief A string with its characters in reverse order.
 * @param text Text
 * @return The reversed text
 */
static int modstring_strrev( INSTANCE * my, intptr_t * params )
{
    int r = string_new( string_get( params[0] ) );
    string_discard( params[0] ) ;
    string_use( r ) ;
    strrev(( char * ) string_get( r ) );
    return r;
}

/**
 * @brief An integer as text, with commas between thousands.
 * @param value Number
 * @return The number, such as "1,234,567"
 */
static int modstring_formatI( INSTANCE * my, intptr_t * params )
{
    int r = string_format( params[0], 0, '.', ',' );
    string_use( r ) ;
    return r;
}

/**
 * @brief A float as text, with commas between thousands and 6 decimals.
 * @param value Number
 * @return The number, such as "1,234.500000"
 */
static int modstring_formatF( INSTANCE * my, intptr_t * params )
{
    int r = string_format( *( float * ) & params[0], -1, '.', ',' );
    string_use( r ) ;
    return r;
}

/**
 * @brief A float as text, with commas between thousands and a given number of decimals.
 * @param value Number
 * @param decimals Number of decimals; 0 leaves out the point
 * @return The number, such as "1,234.50" for 2 decimals
 */
static int modstring_formatFI( INSTANCE * my, intptr_t * params )
{
    int r = string_format( *( float * ) & params[0], params[1], '.', ',' );
    string_use( r ) ;
    return r;
}

/* ----------------------------------------------------------------- */
/* exports                                                           */
/* ----------------------------------------------------------------- */

#include "mod_string_exports.h"

/* ----------------------------------------------------------------- */
