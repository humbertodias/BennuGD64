/* bgdcore strings (mod_string and the runtime's strings.c), on C strings.
   A NULL string counts as empty where the glue allowed it. */

#ifndef __BGC_STRING_H
#define __BGC_STRING_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

extern int32_t bgc_str_len( const char * s );
extern int32_t bgc_str_atoi( const char * s );
extern float   bgc_str_atof( const char * s );
extern int32_t bgc_str_asc( const char * s );           /* first byte, 0 if empty */
/* Position of needle in s from first (from the end if negative), or -1. */
extern int32_t bgc_str_find( const char * s, const char * needle, int32_t first );
extern int32_t bgc_str_find0( const char * s, const char * needle );   /* from the start */

/* The functions below that return char * return a new malloc'd string, which
   the caller owns (the runtime adopts it as a string: string_adopt). */

/* Digits of n into p (at least 12 bytes), as the runtime's _string_ntoa/_utoa. */
extern void    bgc_str_ntoa( char * p, unsigned long n );
extern void    bgc_str_utoa( char * p, unsigned long n );
extern char *  bgc_str_itoa( int32_t n );
extern char *  bgc_str_uitoa( uint32_t n );
extern char *  bgc_str_ftoa( float n );                 /* without trailing zeros */
/* Each byte through table: the runtime's c_upper or c_lower (xctype.h). */
extern char *  bgc_str_map( const char * s, const unsigned char * table );
extern int32_t bgc_str_casecmp( const char * a, const char * b, const unsigned char * upper );
/* len chars from first; first < 0 counts from the end; len < 0 stops |len| - 1
   chars before the end (the runtime's string_substr). */
extern char *  bgc_str_substr( const char * s, int32_t first, int32_t len );
extern char *  bgc_str_pad( const char * s, int32_t total, int32_t align );  /* 0 right, 1 left */
extern char *  bgc_str_strip( const char * s );
extern char *  bgc_str_chr( int32_t c );
extern char *  bgc_str_rev( const char * s );
extern char *  bgc_str_format( double number, int32_t dec, char point, char thousands );

/* mod_string's own arguments: SUBSTR (s, first, len) and (s, first), LPAD,
   RPAD and the three FORMAT. */
extern char *  bgc_str_mid( const char * s, int32_t first, int32_t len );
extern char *  bgc_str_from( const char * s, int32_t first );
extern char *  bgc_str_lpad( const char * s, int32_t total );
extern char *  bgc_str_rpad( const char * s, int32_t total );
extern char *  bgc_str_format_i( int32_t n );
extern char *  bgc_str_format_f( float n );
extern char *  bgc_str_format_fi( float n, int32_t dec );

#ifdef __cplusplus
}
#endif

#endif
