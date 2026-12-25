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

#include <stdlib.h>

#include "bgddl.h"
#include "fmath.h"

/* ---------------------------------------------------------------------- */

/**
 * @brief Seeds the random number generator. The same seed gives the same
 *        sequence of RAND results.
 * @param seed Starting value of the sequence
 * @return 1
 */
static int rand_seed( INSTANCE * my, intptr_t * params )
{
    srand( params[0] ) ;
    return 1 ;
}

/* ---------------------------------------------------------------------- */

/**
 * @brief A random integer between min and max, both included. The bounds can
 *        come in either order.
 * @param min Lowest value
 * @param max Highest value
 */
static int rand_std( INSTANCE * my, intptr_t * params )
{
    int num1 = MIN( params[0], params[1] ) ;
    int num2 = MAX( params[0], params[1] ) ;
    /* 64 bits: the range of two ints can exceed INT_MAX */
    int64_t var = ( int64_t ) num2 - num1 + 1;

    /* rand() / ( RAND_MAX + 1.0 ) is below 1, so the offset stays below var */
    if ( var > RAND_MAX )
        return ( int )( num1 + ( int64_t )( rand() * ((( double ) var ) / (( double ) RAND_MAX + 1.0 ) ) ) );
    else
        return num1 + rand() % ( int )var;
}

/* ----------------------------------------------------------------- */
/* exports                                                           */
/* ----------------------------------------------------------------- */

#include "mod_rand_exports.h"

/* ----------------------------------------------------------------- */
