/*
 * bgdcore math (mod_math). Angles are in thousandths of a degree, as in
 * BennuGD: 90000 is a right angle.
 */

#ifndef __BGC_MATH_H
#define __BGC_MATH_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

extern float   bgc_math_abs( float x );
extern float   bgc_math_pow( float base, float exponent );
extern float   bgc_math_sqrt( float x );
extern float   bgc_math_cos( float angle );
extern float   bgc_math_sin( float angle );
extern float   bgc_math_tan( float angle );
extern float   bgc_math_acos( float x );
extern float   bgc_math_asin( float x );
extern float   bgc_math_atan( float x );
extern float   bgc_math_atan2( float y, float x );
extern int32_t bgc_math_isinf( float x );
extern int32_t bgc_math_isnan( float x );
extern int32_t bgc_math_finite( float x );
extern int32_t bgc_math_fget_angle( int32_t x1, int32_t y1, int32_t x2, int32_t y2 );
extern int32_t bgc_math_fget_dist( int32_t x1, int32_t y1, int32_t x2, int32_t y2 );
extern int32_t bgc_math_near_angle( int32_t angle, int32_t dest, int32_t incr );
extern int32_t bgc_math_get_distx( int32_t angle, int32_t dist );
extern int32_t bgc_math_get_disty( int32_t angle, int32_t dist );

#ifdef __cplusplus
}
#endif

#endif
