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

/* The functions of mod_math, moved here unchanged except for their arguments
   (modules/mod_math/mod_math.c is the glue). Differences of two coordinates
   are taken in double: exact, as the 64-bit params[] subtraction was. */

#define _GNU_SOURCE

#include <math.h>

#include "bgc_math.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

float bgc_math_abs( float x )
{
    return ( x < 0 ) ? -x : x ;
}

float bgc_math_pow( float base, float exponent )
{
    return ( float )pow( base, exponent ) ;
}

float bgc_math_sqrt( float x )
{
    return ( float )sqrt( x ) ;
}

float bgc_math_cos( float angle )
{
    return ( float )cos(( double )( angle * M_PI / 180000.0 ) ) ;
}

float bgc_math_sin( float angle )
{
    return ( float )sin(( double )( angle * M_PI / 180000.0 ) ) ;
}

float bgc_math_tan( float angle )
{
    return ( float )tan(( double )( angle * M_PI / 180000.0 ) ) ;
}

float bgc_math_acos( float x )
{
    return ( float )( acos(( double )x ) * 180000.0 / M_PI ) ;
}

float bgc_math_asin( float x )
{
    return ( float )( asin(( double )x ) * 180000.0 / M_PI ) ;
}

float bgc_math_atan( float x )
{
    return ( float )( atan(( double )x ) * 180000.0 / M_PI ) ;
}

float bgc_math_atan2( float y, float x )
{
    return ( float )( atan2(( double )y, ( double )x ) * 180000.0 / M_PI ) ;
}

int32_t bgc_math_isinf( float x )
{
    return isinf( ( double )x ) ;
}

int32_t bgc_math_isnan( float x )
{
    return isnan( ( double )x ) ;
}

int32_t bgc_math_finite( float x )
{
    return isfinite( ( double )x ) ;
}

int32_t bgc_math_fget_angle( int32_t x1, int32_t y1, int32_t x2, int32_t y2 )
{
    double dx = ( double )x2 - ( double )x1 ;
    double dy = ( double )y2 - ( double )y1 ;
    int angle ;

    if ( dx == 0 ) return ( dy > 0 ) ? 270000L : 90000L ;

    angle = ( int )( atan( dy / dx ) * 180000.0 / M_PI ) ;

    return ( dx > 0 ) ? -angle : -angle + 180000L ;
}

int32_t bgc_math_fget_dist( int32_t x1, int32_t y1, int32_t x2, int32_t y2 )
{
    double dx = ( double )x2 - ( double )x1 ;
    double dy = ( double )y2 - ( double )y1 ;

    double d = sqrt( dx*dx + dy*dy ) ;

    /* Past INT32_MAX the cast is undefined: x86 gave INT32_MIN, ARM
       INT32_MAX. Saturate, so that every platform agrees. */
    return ( d >= 2147483647.0 ) ? INT32_MAX : ( int32_t )d ;
}

int32_t bgc_math_near_angle( int32_t angle, int32_t dest, int32_t incr )
{
    if ( angle < dest && dest - angle > 180000L )
        angle += 360000L ;

    if ( angle > dest && angle - dest > 180000L )
        angle -= 360000L ;

    if ( angle < dest )
    {
        angle += incr ;
        if ( angle > dest ) angle = dest ;
    }
    else
    {
        angle -= incr ;
        if ( angle < dest ) angle = dest ;
    }

    if ( angle < 0 ) return angle + 360000L ;
    if ( angle >= 360000L ) return angle - 360000L ;
    return angle ;
}

int32_t bgc_math_get_distx( int32_t angle, int32_t dist )
{
    double a = angle * M_PI / 180000.0 ;
    return ( int )( dist * cos( a ) ) ;
}

int32_t bgc_math_get_disty( int32_t angle, int32_t dist )
{
    double a = angle * M_PI / 180000.0 ;
    return ( int )( dist * -sin( a ) ) ;
}
