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

#ifdef __cplusplus
}
#endif

#endif
