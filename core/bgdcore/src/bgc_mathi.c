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

/* mod_mathi's own functions (modules/mod_mathi/mod_mathi.c is the glue),
   moved here unchanged. */

#define _GNU_SOURCE
#include <math.h>

#include "bgc_mathi.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

int32_t bgc_mathi_cos( int32_t angle )
{
    return cos(( double )( angle * M_PI / 180000.0 )) * 1000 ;
}

int32_t bgc_mathi_sin( int32_t angle )
{
    return sin(( double )( angle * M_PI / 180000.0 )) * 1000 ;
}

int32_t bgc_mathi_tan( int32_t angle )
{
    return tan(( double )( angle * M_PI / 180000.0 )) * 1000 ;
}

int32_t bgc_mathi_acos( int32_t x )
{
    return acos(( double )( x * 180000.0 / M_PI )) * 1000 ;
}

int32_t bgc_mathi_asin( int32_t x )
{
    return asin(( double )( x * 180000.0 / M_PI )) * 1000 ;
}

int32_t bgc_mathi_atan( int32_t x )
{
    return atan(( double )( x * 180000.0 / M_PI )) * 1000 ;
}

int32_t bgc_mathi_atan2( int32_t y, int32_t x )
{
    return atan2(( double )( y * 180000.0 / M_PI ), ( double )( x * 180000.0 / M_PI )) * 1000 ;
}
