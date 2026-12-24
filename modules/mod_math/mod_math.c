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

#define _GNU_SOURCE

#include "fmath.h"

#include <math.h>

#include <stdio.h>

#include "bgddl.h"

/* --------------------------------------------------------------------------- */
/* Funciones matemáticas */
/* --------------------------------------------------------------------------- */

/**
 * @brief The absolute value of a number.
 * @param value Number
 */
static int math_abs( INSTANCE * my, intptr_t * params )
{
    float num = *( float * ) &params[0] ;
    float res = ( num < 0 ) ? -num : num ;
    return *(( int * )&res ) ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief base raised to the power of exponent.
 * @param base Number to raise
 * @param exponent Power
 */
static int math_pow( INSTANCE * my, intptr_t * params )
{
    float res = ( float )pow( *( float * ) &params[0], *( float * ) &params[1] ) ;
    return *(( int * )&res ) ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief The square root of a number.
 * @param value Number
 */
static int math_sqrt( INSTANCE * my, intptr_t * params )
{
    float res = ( float )sqrt( *( float * ) &params[0] ) ;
    return *(( int * )&res ) ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief The cosine of an angle.
 * @param angle Angle in thousandths of a degree (PI = 180000)
 */
static int math_cos( INSTANCE * my, intptr_t * params )
{
    float param = *( float * ) &params[0] ;
    float res = ( float )cos(( double )( param * M_PI / 180000.0 ) ) ;
    return *(( int * )&res ) ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief The sine of an angle.
 * @param angle Angle in thousandths of a degree (PI = 180000)
 */
static int math_sin( INSTANCE * my, intptr_t * params )
{
    float param = *( float * ) &params[0] ;
    float res = ( float )sin(( double )( param * M_PI / 180000.0 ) ) ;
    return *(( int * )&res ) ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief The tangent of an angle.
 * @param angle Angle in thousandths of a degree (PI = 180000)
 */
static int math_tan( INSTANCE * my, intptr_t * params )
{
    float param = *( float * ) &params[0] ;
    float res = ( float )tan(( double )( param * M_PI / 180000.0 ) ) ;
    return *(( int * )&res ) ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief The angle whose cosine is value.
 * @param value Cosine, from -1 to 1
 * @return Angle in thousandths of a degree, from 0 to 180000
 */
static int math_acos( INSTANCE * my, intptr_t * params )
{
    float param = *( float * ) &params[0] ;
    float res = ( float )( acos(( double )param ) * 180000.0 / M_PI ) ;
    return *(( int * )&res ) ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief The angle whose sine is value.
 * @param value Sine, from -1 to 1
 * @return Angle in thousandths of a degree, from -90000 to 90000
 */
static int math_asin( INSTANCE * my, intptr_t * params )
{
    float param = *( float * ) &params[0] ;
    float res = ( float )( asin(( double )param ) * 180000.0 / M_PI ) ;
    return *(( int * )&res ) ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief The angle whose tangent is value.
 * @param value Tangent
 * @return Angle in thousandths of a degree, from -90000 to 90000
 */
static int math_atan( INSTANCE * my, intptr_t * params )
{
    float param = *( float * ) &params[0] ;
    float res = ( float )( atan(( double )param ) * 180000.0 / M_PI ) ;
    return *(( int * )&res ) ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief The angle of the vector (x, y), using the signs of both to pick the
 *        quadrant.
 * @param y Vertical component
 * @param x Horizontal component
 * @return Angle in thousandths of a degree, from -180000 to 180000
 */
static int math_atan2( INSTANCE * my, intptr_t * params )
{
    float param1 = *( float * ) &params[0],
          param2 = *( float * ) &params[1];
    float res = ( float )( atan2(( double )param1, ( double )param2 ) * 180000.0 / M_PI ) ;
    return *(( int * )&res ) ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Whether a number is infinite.
 * @param value Number
 * @return Non-zero for an infinite value, 0 otherwise
 */
static int math_isinf( INSTANCE * my, intptr_t * params )
{
    double param = ( double ) *( float * ) &params[0] ;
    return isinf( param );
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Whether a number is NaN (not a number).
 * @param value Number
 * @return Non-zero for NaN, 0 otherwise
 */
static int math_isnan( INSTANCE * my, intptr_t * params )
{
    double param = ( double ) *( float * ) &params[0] ;
    return isnan( param );
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Whether a number is neither infinite nor NaN.
 * @param value Number
 * @return Non-zero for a finite value, 0 otherwise
 */
static int math_finite( INSTANCE * my, intptr_t * params )
{
    double param = ( double ) *( float * ) &params[0] ;
    return isfinite( param );
}

/* --------------------------------------------------------------------------- */

/**
 * @brief The angle from point (x1, y1) to point (x2, y2), counter-clockwise
 *        from the right, with y growing downwards as on screen.
 * @param x1 Horizontal position of the start point
 * @param y1 Vertical position of the start point
 * @param x2 Horizontal position of the end point
 * @param y2 Vertical position of the end point
 * @return Angle in thousandths of a degree, from -90000 to 270000; 90000 when
 *         both points are the same
 */
static int math_fget_angle( INSTANCE * my, intptr_t * params )
{
    double dx = params[2] - params[0] ;
    double dy = params[3] - params[1] ;
    int angle ;

    if ( dx == 0 ) return ( dy > 0 ) ? 270000L : 90000L ;

    angle = ( int )( atan( dy / dx ) * 180000.0 / M_PI ) ;

    return ( dx > 0 ) ? -angle : -angle + 180000L ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief The distance between two points.
 * @param x1 Horizontal position of the first point
 * @param y1 Vertical position of the first point
 * @param x2 Horizontal position of the second point
 * @param y2 Vertical position of the second point
 * @return Distance, rounded towards zero
 */
static int math_fget_dist( INSTANCE * my, intptr_t * params )
{
    double dx = params[2] - params[0] ;
    double dy = params[3] - params[1] ;

    return ( int )sqrt( dx*dx + dy*dy ) ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Turns angle towards target the shorter way round by at most step,
 *        without passing target.
 * @param angle Current angle in thousandths of a degree
 * @param target Angle to turn to, in thousandths of a degree
 * @param step Largest turn, in thousandths of a degree
 * @return New angle in thousandths of a degree, from 0 to 359999
 */
static int math_near_angle( INSTANCE * my, intptr_t * params )
{
    int angle = params[0] ;
    int dest  = params[1] ;
    int incr  = params[2] ;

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

/* --------------------------------------------------------------------------- */

/**
 * @brief The horizontal part of a movement of distance in the direction
 *        angle.
 * @param angle Direction in thousandths of a degree, counter-clockwise from
 *        the right
 * @param distance Length of the movement
 * @return distance × cos(angle), rounded towards zero
 */
static int math_get_distx( INSTANCE * my, intptr_t * params )
{
    double angle = params[0] * M_PI / 180000.0 ;
    return ( int )( params[1] * cos( angle ) ) ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief The vertical part of a movement of distance in the direction angle,
 *        with y growing downwards as on screen.
 * @param angle Direction in thousandths of a degree, counter-clockwise from
 *        the right
 * @param distance Length of the movement
 * @return -distance × sin(angle), rounded towards zero
 */
static int math_get_disty( INSTANCE * my, intptr_t * params )
{
    double angle = params[0] * M_PI / 180000.0 ;
    return ( int )( params[1] * -sin( angle ) ) ;
}

/* ----------------------------------------------------------------- */
/* exports                                                           */
/* ----------------------------------------------------------------- */

#include "mod_math_exports.h"

/* ----------------------------------------------------------------- */
