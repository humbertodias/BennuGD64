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

#include "files.h"
#include "xstrings.h"

#include "dlvaracc.h"
#include "bgc_regex.h"

/* ----------------------------------------------------------------- */

enum {
    REGEX_REG = 0
};

/* ----------------------------------------------------------------- */
/* Son las variables que se desea acceder.                           */
/* El interprete completa esta estructura, si la variable existe.    */
/* (usada en tiempo de ejecución)                                    */

DLVARFIXUP __bgdexport( mod_regex, globals_fixup) [] =   {
    /* Nombre de variable global, puntero al dato, tamaño del elemento, cantidad de elementos */
                                { "regex_reg", NULL, -1, -1 },
                                { NULL, NULL, -1, -1 }
                                };

/* ----------------------------------------------------------------- */

/* The registers of a match as the REGEX_REG strings. */

static void fill_regex_reg( const char * str, const bgc_regex_regs * regs )
{
    int * regex_reg = ( int * ) &GLODWORD( mod_regex, REGEX_REG ) ;
    int n ;

    for ( n = 0 ; n < regs->count ; n++ )
    {
        string_discard( regex_reg[n] ) ;
        regex_reg[n] = string_newa( str + regs->start[n], regs->end[n] - regs->start[n] ) ;
        string_use( regex_reg[n] ) ;
    }
}

/* ----------------------------------------------------------------- */

/**
 * @brief Searches a text for a POSIX extended regular expression.
 * Fills REGEX_REG[0] with the match and REGEX_REG[1] to REGEX_REG[15] with the groups of the expression.
 * Letter case is ignored.
 * @param pattern Regular expression
 * @param text Text to search
 * @return Position of the match, in bytes from 0; -1 if there is none or the expression is not valid
 */
static int modregex_regex( INSTANCE * my, intptr_t * params )
{
    const char * str = string_get( params[1] ) ;
    bgc_regex_regs regs ;
    int result = bgc_regex_search( string_get( params[0] ), str, &regs ) ;

    if ( result != -1 ) fill_regex_reg( str, &regs ) ;
    string_discard( params[0] ) ;
    string_discard( params[1] ) ;
    return result ;
}

/**
 * @brief Replaces every match of a POSIX extended regular expression in a text.
 * REGEX_REG is filled with the first match and its groups, as REGEX does. Unlike REGEX, letter case matters.
 * @param pattern Regular expression
 * @param replacement Text to put in place of each match; \0 stands for the match and \1 to \9 for its groups
 * @param text Text to search
 * @return The text with the replacements; the text unchanged if nothing matches or the expression is not valid
 */
static int modregex_regex_replace( INSTANCE * my, intptr_t * params )
{
    const char * str = string_get( params[2] ) ;
    bgc_regex_regs first ;
    char * result = bgc_regex_replace( string_get( params[0] ), string_get( params[1] ), str, &first ) ;
    int result_string ;

    fill_regex_reg( str, &first ) ;
    string_discard( params[0] ) ;
    string_discard( params[1] ) ;
    string_discard( params[2] ) ;

    result_string = string_new( result ) ;
    string_use( result_string ) ;
    free( result ) ;
    return result_string ;
}

/* SPLIT's pieces go in the string array, one after another. */

static void split_piece( void * ctx, const char * text, int length )
{
    int ** slot = ( int ** ) ctx ;

    **slot = string_newa( text, length ) ;
    string_use( **slot ) ;
    ( *slot )++ ;
}

/**
 * @brief Splits a text at each match of a POSIX extended regular expression.
 * Letter case matters.
 * @param pattern Regular expression that matches the separators
 * @param text Text to split
 * @param array Address of the first element of a string array, which receives the pieces
 * @param size Number of elements in the array; once it is full, the rest of the text is left out
 * @return Number of pieces stored; 0 if the expression is not valid
 */
static int modregex_split( INSTANCE * my, intptr_t * params )
{
    int * result_array = ( int * ) params[2] ;
    int count = bgc_regex_split( string_get( params[0] ), string_get( params[1] ), params[3], split_piece, &result_array ) ;

    string_discard( params[0] ) ;
    string_discard( params[1] ) ;
    return count ;
}

/**
 * @brief Joins the strings of an array, with a separator between them.
 * @param separator Text to put between the strings
 * @param array Address of the first element of a string array
 * @param count Number of strings to join
 * @return The joined text
 */
static int modregex_join( INSTANCE * my, intptr_t * params )
{
    int * string_array = ( int * ) params[1] ;
    int count = params[2] ;
    const char ** parts = malloc( sizeof( char * ) * ( count > 0 ? count : 1 ) ) ;
    char * buffer ;
    int result ;
    int n ;

    for ( n = 0 ; n < count ; n++ ) parts[n] = string_get( string_array[n] ) ;
    buffer = bgc_str_join( string_get( params[0] ), parts, count ) ;
    free( parts ) ;
    result = string_new( buffer ) ;
    free( buffer ) ;
    string_use( result ) ;
    string_discard( params[0] ) ;
    return result ;
}

/* ----------------------------------------------------------------- */
/* exports                                                           */
/* ----------------------------------------------------------------- */

#include "mod_regex_exports.h"

/* ----------------------------------------------------------------- */
