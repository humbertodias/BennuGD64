/*
 *  Copyright (C) 2006-2019 SplinterGU (Fenix/BennuGD)
 *  Copyright (C) 2002-2006 Fenix Team (Fenix)
 *  Copyright (C) 1999-2002 José Luis Cebrián Pagüe (Fenix)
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

/* mod_sort's sorting (modules/mod_sort/mod_sort.c), moved here unchanged
   except for taking the key's type and strings from the module. */

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "bgc_sort.h"

static int keyoffset = 0;
static const char * ( * key_string )( int id ) = NULL;

/*
 *  Comparison functions used by sort_variables
 */

static int compare_int( const int32_t * a, const int32_t * b )
{
    int32_t va = *( int32_t * )(( uint8_t * )a + keyoffset ) ;
    int32_t vb = *( int32_t * )(( uint8_t * )b + keyoffset ) ;
    return ( va > vb ) - ( va < vb ) ;
}

static int compare_dword( const uint32_t * a, const uint32_t * b )
{
    uint32_t va = *( uint32_t * )(( uint8_t * )a + keyoffset ) ;
    uint32_t vb = *( uint32_t * )(( uint8_t * )b + keyoffset ) ;
    return ( va > vb ) - ( va < vb ) ;
}

static int compare_word( const uint16_t * a, const uint16_t * b )
{
    return *( uint16_t * )(( uint8_t * )a + keyoffset ) - *( uint16_t * )(( uint8_t * )b + keyoffset );
}

static int compare_short( const int16_t * a, const int16_t * b )
{
    return *( int16_t * )(( uint8_t * )a + keyoffset ) - *( int16_t * )(( uint8_t * )b + keyoffset );
}

static int compare_byte( const uint8_t * a, const uint8_t * b )
{
    return *( uint8_t * )(( uint8_t * )a + keyoffset ) - *( uint8_t * )(( uint8_t * )b + keyoffset );
}

static int compare_sbyte( const int8_t * a, const int8_t * b )
{
    return *( int8_t * )(( uint8_t * )a + keyoffset ) - *( int8_t * )(( uint8_t * )b + keyoffset );
}

static int compare_float( const float * a, const float * b )
{
    float va = *( float * )(( uint8_t * )a + keyoffset ) ;
    float vb = *( float * )(( uint8_t * )b + keyoffset ) ;
    return ( va > vb ) - ( va < vb ) ;
}

static int compare_string( const int * a, const int * b )
{
    return strcmp( key_string( *( int * )(( uint8_t * )a + keyoffset ) ), key_string( *( int * )(( uint8_t * )b + keyoffset ) ) );
}

int bgc_sort( void * data, int key_offset, int key_type, int element_size, int elements,
              const char * ( * string_get )( int id ) )
{
    int ( *compare )( const void *, const void * ) = NULL;

    keyoffset = key_offset;
    key_string = string_get;

    switch ( key_type )
    {
        case BGC_KEY_INT:
            compare = ( int ( * )( const void*, const void* ) ) compare_int;
            break;

        case BGC_KEY_WORD:
            compare = ( int ( * )( const void*, const void* ) ) compare_word;
            break;

        case BGC_KEY_DWORD:
            compare = ( int ( * )( const void*, const void* ) ) compare_dword;
            break;

        case BGC_KEY_SHORT:
            compare = ( int ( * )( const void*, const void* ) ) compare_short;
            break;

        case BGC_KEY_BYTE:
            compare = ( int ( * )( const void*, const void* ) ) compare_byte;
            break;

        case BGC_KEY_SBYTE:
            compare = ( int ( * )( const void*, const void* ) ) compare_sbyte;
            break;

        case BGC_KEY_STRING:
            compare = ( int ( * )( const void*, const void* ) ) compare_string;
            break;

        case BGC_KEY_FLOAT:
            compare = ( int ( * )( const void*, const void* ) ) compare_float;
            break;

        default:
            /* key error, invalid datatype */
            return 0;
    }

    qsort( data, elements, element_size, compare );
    return 1;
}

/*
 * Auxiliary QSort functions
 *
 */

static double GetData( uint8_t *Data, int pos, const intptr_t *params )
{
    if ( params[4] == sizeof( uint8_t ) ) return Data[pos*params[1] + params[3]];
    if ( params[4] == sizeof( uint16_t ) ) return *( uint16_t * )( &Data[pos*params[1] + params[3]] );
    if ( params[4] == sizeof( int ) && params[5] == 0 ) return *( int * )( &Data[pos*params[1] + params[3]] );
    if ( params[4] == sizeof( float ) && params[5] == 1 ) return *( float * )( &Data[pos*params[1] + params[3]] );
    return 1 ;
}

static void QuickSort( uint8_t *Data, int inf, int sup, const intptr_t *params, uint8_t *x )
{
    register int left, rigth;
    double middle;
    left = inf;
    rigth = sup;
    middle = GetData( Data, ( left + rigth ) >> 1, params );
    do
    {
        while ( GetData( Data, left, params ) < middle && left < sup ) left++;
        while ( middle < GetData( Data, rigth, params ) && rigth > inf ) rigth--;

        if ( left <= rigth )
        {
            memcpy( x, &Data[left*params[1]], params[1] );
            memcpy( &Data[left*params[1]], &Data[rigth*params[1]], params[1] );
            memcpy( &Data[rigth*params[1]], x, params[1] );
            left++;
            rigth--;
        }
    }
    while ( left <= rigth );

    if ( inf < rigth ) QuickSort( Data, inf, rigth, params, x );
    if ( left < sup ) QuickSort( Data, left, sup, params, x );
}

void bgc_quicksort( void * data, int element_size, int count, int key_offset, int key_size, int key_type )
{
    /* QuickSort and GetData read the arguments as QUICKSORT's params[]. */
    const intptr_t params[6] = { 0, element_size, count, key_offset, key_size, key_type };
    uint8_t *Data = ( uint8_t * )data;
    uint8_t *x ;

    if ( params[2] < 2 || params[1] <= 0 ) return ;
    x = ( uint8_t * )malloc( params[1] );
    if ( !x ) return ;
    QuickSort( Data, 0, params[2] - 1, params, x );
    free( x );
}
