/* String functions of mod_string and of the runtime (core/bgdcore/src/strings.c),
   moved here unchanged except for taking and returning C strings. The runtime
   keeps the string handles: it adopts what these return (string_adopt). */

#include <assert.h>
#include <ctype.h>
#include <stdio.h>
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

void bgc_str_ntoa( char *p, unsigned long n )
{
    char * i = p ;

    p += 10;
    if (( long ) n < 0 )
    {
        * i++ = '-';
        p++ ;
        n = ( unsigned long )( -( long )n ) ;
    }

    * p = '\0';
    do
    {
        * --p = '0' + ( n % 10 );
    }
    while ( n /= 10 ) ;

    if ( p > i ) while (( *i++ = *p++ ) ) ;
}

void bgc_str_utoa( char *p, unsigned long n )
{
    char * i = p ;

    p += 10;

    * p = '\0';
    do
    {
        * --p = '0' + ( n % 10 );
    }
    while ( n /= 10 ) ;

    if ( p > i ) while (( *i++ = *p++ ) ) ;
}

char * bgc_str_itoa( int32_t n )
{
    char * str = ( char * ) malloc( 16 ) ;
    assert( str ) ;
    bgc_str_ntoa( str, n ) ;
    return str ;
}

char * bgc_str_uitoa( uint32_t n )
{
    char * str = ( char * ) malloc( 16 ) ;
    assert( str ) ;
    bgc_str_utoa( str, n ) ;
    return str ;
}

char * bgc_str_ftoa( float n )
{
    char * str = ( char * ) malloc( 32 ), * ptr = str;

    assert( str )  ;

    ptr += sprintf( str, "%f", n ) - 1;

    while ( ptr >= str )
    {
        if ( *ptr != '0' ) break ;
        *ptr-- = 0 ;
    }
    if ( ptr >= str && *ptr == '.' ) *ptr = 0 ;
    if ( *str == 0 )
    {
        *str = '0';
        *( str + 1 ) = '\0';
    }
    return str ;
}

char * bgc_str_map( const char * str, const unsigned char * table )
{
    char * base, * ptr ;

    assert( str ) ;
    base = ( char * )malloc( strlen( str ) + 1 ) ;
    assert( base ) ;
    for ( ptr = base; *str ; ptr++, str++ ) *ptr = table[( unsigned char ) *str] ;
    ptr[0] = '\0' ;
    return base ;
}

int32_t bgc_str_casecmp( const char * a, const char * b, const unsigned char * upper )
{
    const unsigned char * str1 = ( const unsigned char * ) a ;
    const unsigned char * str2 = ( const unsigned char * ) b ;

    while ( *str1 || *str2 )
    {
        if ( upper[*str1] != upper[*str2] ) return upper[*str1] - upper[*str2];

        str1++;
        str2++;
    }

    return 0 ;
}

char * bgc_str_substr( const char * str, int32_t first, int32_t len )
{
    char * ptr ;
    int    rlen ;

    assert( str ) ;
    rlen = strlen( str ) ;
    if ( first < 0 )
    {
        first = rlen + first ;
        if ( first < 0 ) return strdup( "" ) ;
    }
    else
        if ( first > ( rlen - 1 ) ) return strdup( "" ) ;

    if ( len < 0 )
    {
        len = rlen + ( len + 2 ) - first - 1 ;
        if ( len < 1 ) return strdup( "" ) ;
    }

    if (( first + len ) > rlen ) len = ( rlen - first ) ;

    ptr = ( char * )malloc( len + 1 ) ;
    assert( ptr ) ;
    memcpy( ptr, str + first, len ) ;
    ptr[len] = '\0' ;
    return ptr ;
}

char * bgc_str_pad( const char * ptr, int32_t total, int32_t align )
{
    int    len;
    int    spaces = 0;
    char * str;

    assert( ptr );
    len = strlen( ptr );
    if ( len < total ) spaces = total - len;

    if ( !spaces ) return strdup( ptr ) ;

    str = malloc( total + 1 );
    assert( str );

    if ( !align )
    {
        memset( str, ' ', spaces );
        strcpy( str + spaces, ptr ) ;
    }
    else
    {
        strcpy( str, ptr ) ;
        memset( str + len, ' ', spaces ) ;
        str[total] = '\0';
    }
    return str ;
}

char * bgc_str_strip( const char * str )
{
    char * base, * ptr ;

    assert( str ) ;
    ptr = base = strdup( str ) ;
    assert( ptr ) ;

    while ( *str == ' ' || *str == '\n' || *str == '\r' || *str == '\t' ) str++;
    while ( *str ) *ptr++ = *str++;
    while ( ptr > base && ( ptr[-1] == ' ' || ptr[-1] == '\n' || ptr[-1] == '\r' || ptr[-1] == '\t' ) ) ptr--;
    *ptr = '\0';
    return base ;
}

char * bgc_str_chr( int32_t c )
{
    char * str = malloc( 2 ) ;
    assert( str ) ;
    str[0] = ( char )( unsigned char ) c ;
    str[1] = '\0' ;
    return str ;
}

char * bgc_str_rev( const char * s )
{
    char * start = strdup( s ? s : "" ), * left = start, * str = start ;
    char ch ;

    assert( start ) ;
    if ( !*str ) return start ;
    while ( *str ) str++ ;
    str-- ;
    while ( left < str )
    {
        ch = *left;
        *left++ = *str;
        *str-- = ch;
    }
    return start ;
}

char * bgc_str_format( double number, int32_t dec, char point, char thousands )
{
    char * str = malloc( 128 );
    char * s = str, * t, * p = NULL;
    int c, neg ;

    assert( str );

    if ( dec == -1 )
        s += sprintf( str, "%f", number );
    else
        s += sprintf( str, "%.*f", dec, number );

    neg = (*str == '-') ? 1 : 0;

    if ( dec )
    {
        p = str;
        while ( *p && *p != '.' ) p++;
        if ( *p ) *p = point;
    }
    else
    {
        p = s;
    }

    /* p = where decimal point is */
    /* s = where '\0' is */

    if ( thousands )
        t = s + (p - (str + neg) - 1 ) / 3;
    else
        t = s;

    c = 0;
    while ( s >= str )
    {
        if ( isdigit( *s ) && s < p )
        {
            if ( c == 3 )
            {
                *t-- = thousands ;
                c = 0;
                continue;
            }
            else
                c++;
        }
        *t-- = *s-- ;
    }
    return str ;
}

char * bgc_str_mid( const char * s, int32_t first, int32_t len )
{
    return bgc_str_substr( s, first, ( len < 0 ) ? ( len - 1 ) : len ) ;
}

char * bgc_str_from( const char * s, int32_t first )
{
    return bgc_str_substr( s, first, -1 ) ;
}

char * bgc_str_lpad( const char * s, int32_t total )
{
    return bgc_str_pad( s, total, 0 ) ;
}

char * bgc_str_rpad( const char * s, int32_t total )
{
    return bgc_str_pad( s, total, 1 ) ;
}

char * bgc_str_format_i( int32_t n )
{
    return bgc_str_format( n, 0, '.', ',' ) ;
}

char * bgc_str_format_f( float n )
{
    return bgc_str_format( n, -1, '.', ',' ) ;
}

char * bgc_str_format_fi( float n, int32_t dec )
{
    return bgc_str_format( n, dec, '.', ',' ) ;
}
