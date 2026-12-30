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

/*
 * mod_timers' engine (bgc_proc.h): the TIMER global, from a clock the module
 * reads (SDL's or the console's).
 */

#include "bgc_proc.h"

/* ----------------------------------------------------------------- */

void bgc_timers_advance( int * timer, int now_ms )
{
    static int initial_ticktimer[BGC_TIMERS] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0} ;
    static int ltimer[BGC_TIMERS] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1} ; // -1 to force initial_ticktimer update
    int i ;

    for ( i = 0 ; i < BGC_TIMERS ; i++ )
    {
        if ( timer[i] != ltimer[i] ) initial_ticktimer[i] = now_ms - ( timer[i] * 10 ) ;
        ltimer[i] = timer[i] = ( now_ms - initial_ticktimer[i] ) / 10 ;
    }
}

/* ----------------------------------------------------------------- */
