/* String functions of mod_string and of the runtime (core/bgdrtm/src/strings.c:
   string_find), moved here unchanged except for taking C strings. */

#include <stdlib.h>
#include <string.h>

#include "bgc_string.h"

int32_t bgc_str_len( const char * s )
{
    return s ? strlen( s ) : 0 ;
}

int32_t bgc_str_atoi( const char * s )
{
    return s ? atoi( s ) : 0 ;
}

float bgc_str_atof( const char * s )
{
    return ( float )( s ? atof( s ) : 0 ) ;
}

int32_t bgc_str_asc( const char * s )
{
    return s ? *( const unsigned char * ) s : '\0' ;
}

int32_t bgc_str_find( const char * s, const char * needle, int32_t first )
{
    const char * str1 = s ;
    const char * p = s, * p1, * p2 ;

    if ( first < 0 )
    {
        first += strlen( str1 ) ;
        if ( first < 0 ) return -1;
        str1 += first;
    }
    else
    {
        /* Avoid use strlen */
        while ( first-- && *str1 ) str1++;
        if ( !*str1 ) return -1;
    }

    while ( *str1 )
    {
        if ( *str1 == *needle )
        {
            p1 = str1 + 1;
            p2 = needle + 1;

            while ( *p1 && *p2 && *p1 == *p2 )
            {
                p1++;
                p2++;
            }
            if ( !*p2 ) return str1 - p;
        }
        str1++;
    }

    return -1 ;
}

int32_t bgc_str_find0( const char * s, const char * needle )
{
    return bgc_str_find( s, needle, 0 ) ;
}
