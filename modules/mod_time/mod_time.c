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
    return time( 0 ) ;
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
    char buffer[128] ;
    char * format ;
    struct tm * t ;
    int ret ;
    time_t tim ;
    char * base ;

#ifdef _WIN32
    /* aux buffer to make all changes... */
    char aux[128] ;
    unsigned char pos ;
#endif

    format = base = strdup( string_get( params[0] ) ) ;
    string_discard( params[0] ) ;

#ifdef _WIN32
    /* Addapting win32 strftime formats to linux formats */
    /* HEAVY PATCH... :( */
    /* One input character can write up to 5 characters (%C -> %%C%Y), so
       stop while there is room for them and the terminator */
    pos = 0 ;
    while ( *format && pos < sizeof( aux ) - 5 )
    {
        switch ( *format )
        {
            case '%': /* MIGHT NEED CONVERSION... */
                aux[pos] = *format ;
                pos++ ;
                format++ ;
                switch ( *format )
                {
                    case 'e':
                        aux[pos++] = '#' ;
                        aux[pos] = 'd' ;
                        break ;
                    case 'l':
                        aux[pos++] = '#' ;
                        aux[pos] = 'I' ;
                        break ;
                    case 'k':
                        aux[pos++] = '#' ;
                        aux[pos] = 'H' ;
                        break ;
                    case 'P':
                        aux[pos] = 'p' ;
                        break ;

                    case 'C':
                        aux[pos++] = '%' ;
                        aux[pos++] = *format ;
                        aux[pos++] = '%' ;
                        aux[pos] = 'Y' ;
                        break ;

                    case 'u':
                        aux[pos++] = '%' ;
                        aux[pos++] = *format ;
                        aux[pos++] = '%' ;
                        aux[pos] = 'w' ;
                        break ;

                    case '%':   //MUST BE %%%% TO KEEP 2 IN POSTPROCESS
                        aux[pos++] = '%' ;
                        aux[pos++] = '%' ;
                        aux[pos] = '%' ;
                        break ;

                    default:
                        aux[pos] = *format ;
                        break ;
                }
                break ;

            default: aux[pos] = *format ;
                break ;
        }
        if ( *format ) format++ ; /* a trailing % already reached the end */
        pos++ ;
    }
    aux[pos] = 0 ;
    format = aux ;
#endif

    tim = ( time_t ) params[1] ;
    t = localtime( &tim ) ;
    /* strftime returns 0 (buffer contents undefined) when the result doesn't fit */
    if ( !t || !strftime( buffer, sizeof( buffer ), format, t ) )
    {
        free( base ) ;
        ret = string_new( "" ) ;
        string_use( ret ) ;
        return ret ;
    }

#ifdef _WIN32
    /* win32 postprocess */
    aux[0] = '\0' ;
    format = buffer ;
    pos = 0 ;
    while ( *format )
    {
        switch ( *format )
        {
            case '%':
                format++ ;
                switch ( *format )
                {
                    case 'u':
                        format++ ;
                        if ( *format == '0' ) *format = '7' ;
                        aux[pos] = *format ;
                        break ;

                    case 'C':
                        format++ ;
                        aux[pos++] = *format ;
                        format++ ;
                        aux[pos] = *format ;
                        format++ ;
                        format++ ;
                        break ;

                    default:
                        aux[pos] = *format ;
                        break ;
                }
                break ;

            default:
                aux[pos] = *format ;
                break ;
        }
        format++ ;
        pos++;
    }
    aux[pos] = '\0' ;
    strcpy( buffer, aux ) ;
#endif

    ret = string_new( buffer ) ;
    string_use( ret ) ;

    free( base ) ;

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
