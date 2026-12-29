/* bgdcore random numbers (mod_rand), on the C library's rand(). */

#ifndef __BGC_RAND_H
#define __BGC_RAND_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

extern int32_t bgc_rand_seed( int32_t seed );           /* returns 1 */
extern int32_t bgc_rand( int32_t min, int32_t max );    /* min..max, in either order */

#ifdef __cplusplus
}
#endif

#endif
