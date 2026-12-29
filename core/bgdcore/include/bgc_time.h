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

#ifndef __BGC_TIME_H
#define __BGC_TIME_H

#include <stdint.h>

/* mod_time's TIME and FTIME. GET_TIMER stays in the module: it reads SDL's or
   the console's clock. */

extern int32_t bgc_time_now( void );
/* when formatted with strftime in local time, as a new malloc'd string; "" if
   the result does not fit in 127 characters. On Windows the formats Windows'
   strftime lacks (%e %l %k %P %C %u) are rewritten first. */
extern char *  bgc_time_ftime( const char * fmt, int32_t when );

#endif
