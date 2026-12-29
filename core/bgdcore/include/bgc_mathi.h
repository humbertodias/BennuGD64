/*
 *  Copyright (C) 2006-2019 SplinterGU (Fenix/BennuGD)
 *  Copyright (C) 2002-2006 Fenix Team (Fenix)
 *  Copyright (C) 1999-2002 José Luis Cebrián Pagüe (Fenix)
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

#ifndef __BGC_MATHI_H
#define __BGC_MATHI_H

#include <stdint.h>

/* mod_mathi's own functions: angles in thousandths of a degree, results times
   1000, truncated to an int. mod_mathi exports them as returning a float, but
   returns these ints, so the VM sees an int's bits as a float; that is kept.
   Its other functions are mod_math's (bgc_math.h). */

extern int32_t bgc_mathi_cos( int32_t angle );
extern int32_t bgc_mathi_sin( int32_t angle );
extern int32_t bgc_mathi_tan( int32_t angle );
/* x is turned into thousandths of a degree before acos, asin and atan, as
   mod_mathi does: out of [-1, 1] for any x but 0, so mostly not a number. */
extern int32_t bgc_mathi_acos( int32_t x );
extern int32_t bgc_mathi_asin( int32_t x );
extern int32_t bgc_mathi_atan( int32_t x );
extern int32_t bgc_mathi_atan2( int32_t y, int32_t x );

#endif
