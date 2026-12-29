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

/* The system functions are glue over bgdcore: mod_mathi's own ones in
   core/bgdcore/src/bgc_mathi.c, the ones it shares with mod_math in
   bgc_math.c. */

#include <stddef.h>
#include <string.h>

#include "bgddl.h"
#include "bgc_math.h"
#include "bgc_mathi.h"

/* A float result goes back as its bits, as mod_math's glue does. */
static int mathi_float( float res )
{
    int32_t bits ;
    memcpy( &bits, &res, sizeof( bits ) ) ;
    return bits ;
}

#define PARAM_F( k ) bgd_param_float( params[( k )] )

static int math_abs( INSTANCE * my, intptr_t * params )        { return mathi_float( bgc_math_abs( PARAM_F( 0 ) ) ) ; }
static int math_pow( INSTANCE * my, intptr_t * params )        { return mathi_float( bgc_math_pow( PARAM_F( 0 ), PARAM_F( 1 ) ) ) ; }
static int math_sqrt( INSTANCE * my, intptr_t * params )       { return mathi_float( bgc_math_sqrt( PARAM_F( 0 ) ) ) ; }
static int math_cos( INSTANCE * my, intptr_t * params )        { return bgc_mathi_cos( params[0] ) ; }
static int math_sin( INSTANCE * my, intptr_t * params )        { return bgc_mathi_sin( params[0] ) ; }
static int math_tan( INSTANCE * my, intptr_t * params )        { return bgc_mathi_tan( params[0] ) ; }
static int math_acos( INSTANCE * my, intptr_t * params )       { return bgc_mathi_acos( params[0] ) ; }
static int math_asin( INSTANCE * my, intptr_t * params )       { return bgc_mathi_asin( params[0] ) ; }
static int math_atan( INSTANCE * my, intptr_t * params )       { return bgc_mathi_atan( params[0] ) ; }
static int math_atan2( INSTANCE * my, intptr_t * params )      { return bgc_mathi_atan2( params[0], params[1] ) ; }
static int math_isinf( INSTANCE * my, intptr_t * params )      { return bgc_math_isinf( PARAM_F( 0 ) ) ; }
static int math_isnan( INSTANCE * my, intptr_t * params )      { return bgc_math_isnan( PARAM_F( 0 ) ) ; }
static int math_finite( INSTANCE * my, intptr_t * params )     { return bgc_math_finite( PARAM_F( 0 ) ) ; }
static int math_fget_angle( INSTANCE * my, intptr_t * params ) { return bgc_math_fget_angle( params[0], params[1], params[2], params[3] ) ; }
static int math_fget_dist( INSTANCE * my, intptr_t * params )  { return bgc_math_fget_dist( params[0], params[1], params[2], params[3] ) ; }
static int math_near_angle( INSTANCE * my, intptr_t * params ) { return bgc_math_near_angle( params[0], params[1], params[2] ) ; }
static int math_get_distx( INSTANCE * my, intptr_t * params )  { return bgc_math_get_distx( params[0], params[1] ) ; }
static int math_get_disty( INSTANCE * my, intptr_t * params )  { return bgc_math_get_disty( params[0], params[1] ) ; }

/* --------------------------------------------------------------------------- */

#include "mod_mathi_exports.h"

/* ----------------------------------------------------------------- */
