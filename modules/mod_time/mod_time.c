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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "bgddl.h"
#include "files.h"
#include "xstrings.h"
#include "bgc_time.h"   /* bgdcore: TIME and FTIME, see core/bgdcore/src/bgc_time.c */

#include <SDL3/SDL.h>
#include "sdl3_compat.h"
#ifdef TARGET_PS4
#include "ps4_platform.h"
#endif
#ifdef TARGET_PS5
#include "ps5_platform.h"
#endif

#include <time.h>

/* --------------------------------------------------------------------------- */
/* Timer                                                                       */

/**
 * @brief The time elapsed since SDL started, in milliseconds (on PS4 and
 * PS5, the process time).
 * @return Milliseconds
 */
static int modtime_get_timer( INSTANCE * my, intptr_t * params )
{
#ifdef TARGET_PS4
    return ps4_platform_get_ticks_ms() ;
#elif defined(TARGET_PS5)
    return ps5_platform_get_ticks_ms() ;
#else
    return SDL_GetTicks() ;
#endif
}

/* --------------------------------------------------------------------------- */
/* Hora del día                                                                */

/**
 * @brief The current time, in seconds since 1970-01-01 00:00:00 UTC.
 * @return Seconds
 */
static int modtime_time( INSTANCE * my, intptr_t * params )
{
    return bgc_time_now() ;
}

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : modtime_ftime
 *
 *  Returns parts of the date
 *
 *  PARAMS:
 *      no params
 *
 *  RETURN VALUE:
 *      pointer to a string value...
 *
 */

/**
 * @brief Formats a time as text, in local time, with the C strftime()
 * conversions (%Y year, %m month, %d day, %H hour, %M minute, %S second and
 * so on).
 * @param format Format text with % conversions; the result can't be longer
 * than 127 characters
 * @param time Time in seconds since 1970-01-01 00:00:00 UTC, as TIME returns
 * @return The formatted text, or an empty string if it would be longer than
 * 127 characters, is empty, or the time can't be converted
 */
static int modtime_ftime( INSTANCE * my, intptr_t * params )
{
    int ret = string_adopt( bgc_time_ftime( string_get( params[0] ), params[1] ) ) ;
    string_discard( params[0] ) ;
    string_use( ret ) ;
    return ret ;
}

/* --------------------------------------------------------------------------- */

void __bgdexport( mod_time, module_initialize )()
{
    /* SDL3: timers are always available; SDL_INIT_TIMER was removed */
}

/* --------------------------------------------------------------------------- */

void __bgdexport( mod_time, module_finalize )()
{
}

/* --------------------------------------------------------------------------- */
/* exports                                                                     */
/* --------------------------------------------------------------------------- */

#include "mod_time_exports.h"

/* --------------------------------------------------------------------------- */
