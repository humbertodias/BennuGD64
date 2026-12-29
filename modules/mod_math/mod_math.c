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

/* The system functions are glue over bgdcore (core/bgdcore/src/bgc_math.c). */

#include <stddef.h>

#include "bgddl.h"
#include "bgc_math.h"

/* --------------------------------------------------------------------------- */
/* Funciones matemáticas */
/* --------------------------------------------------------------------------- */

/**
 * @brief The absolute value of a number.
 * @param value Number
 */
static int math_abs( INSTANCE * my, intptr_t * params )
{
    float res = bgc_math_abs( bgd_param_float( params[0] ) ) ;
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
    float res = bgc_math_pow( bgd_param_float( params[0] ), bgd_param_float( params[1] ) ) ;
    return *(( int * )&res ) ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief The square root of a number.
 * @param value Number
 */
static int math_sqrt( INSTANCE * my, intptr_t * params )
{
    float res = bgc_math_sqrt( bgd_param_float( params[0] ) ) ;
    return *(( int * )&res ) ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief The cosine of an angle.
 * @param angle Angle in thousandths of a degree (PI = 180000)
 */
static int math_cos( INSTANCE * my, intptr_t * params )
{
    float res = bgc_math_cos( bgd_param_float( params[0] ) ) ;
    return *(( int * )&res ) ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief The sine of an angle.
 * @param angle Angle in thousandths of a degree (PI = 180000)
 */
static int math_sin( INSTANCE * my, intptr_t * params )
{
    float res = bgc_math_sin( bgd_param_float( params[0] ) ) ;
    return *(( int * )&res ) ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief The tangent of an angle.
 * @param angle Angle in thousandths of a degree (PI = 180000)
 */
static int math_tan( INSTANCE * my, intptr_t * params )
{
    float res = bgc_math_tan( bgd_param_float( params[0] ) ) ;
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
    float res = bgc_math_acos( bgd_param_float( params[0] ) ) ;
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
    float res = bgc_math_asin( bgd_param_float( params[0] ) ) ;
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
    float res = bgc_math_atan( bgd_param_float( params[0] ) ) ;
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
    float res = bgc_math_atan2( bgd_param_float( params[0] ), bgd_param_float( params[1] ) ) ;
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
    return bgc_math_isinf( bgd_param_float( params[0] ) ) ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Whether a number is NaN (not a number).
 * @param value Number
 * @return Non-zero for NaN, 0 otherwise
 */
static int math_isnan( INSTANCE * my, intptr_t * params )
{
    return bgc_math_isnan( bgd_param_float( params[0] ) ) ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Whether a number is neither infinite nor NaN.
 * @param value Number
 * @return Non-zero for a finite value, 0 otherwise
 */
static int math_finite( INSTANCE * my, intptr_t * params )
{
    return bgc_math_finite( bgd_param_float( params[0] ) ) ;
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
    return bgc_math_fget_angle( params[0], params[1], params[2], params[3] ) ;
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
    return bgc_math_fget_dist( params[0], params[1], params[2], params[3] ) ;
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
    return bgc_math_near_angle( params[0], params[1], params[2] ) ;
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
    return bgc_math_get_distx( params[0], params[1] ) ;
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
    return bgc_math_get_disty( params[0], params[1] ) ;
}

/* ----------------------------------------------------------------- */
/* exports                                                           */
/* ----------------------------------------------------------------- */

#include "mod_math_exports.h"

/* ----------------------------------------------------------------- */
