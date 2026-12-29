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

#ifndef __BGC_MEM_H
#define __BGC_MEM_H

/* mod_mem's functions on memory. ALLOC and the rest stay in the module: they
   use the runtime's allocator and script addresses. */

extern int  bgc_mem_cmp( const void * a, const void * b, int size ) ;
extern void bgc_mem_move( void * dst, const void * src, int size ) ;
extern void bgc_mem_copy( void * dst, const void * src, int size ) ;
extern void bgc_mem_set( void * dst, int value, int size ) ;
extern void bgc_mem_setw( void * dst, int value, int count ) ;   /* count 16-bit values */
extern void bgc_mem_seti( void * dst, int value, int count ) ;   /* count 32-bit values */

/* The machine's free and total memory in bytes, at most INT_MAX; -1 on error,
   0 where the platform does not say. */
extern int  bgc_mem_available( void ) ;
extern int  bgc_mem_total( void ) ;

#endif
