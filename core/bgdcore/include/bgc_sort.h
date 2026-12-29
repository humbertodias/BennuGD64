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

#ifndef __BGC_SORT_H
#define __BGC_SORT_H

/* mod_sort's sorting, on plain memory: the module works out the elements' size
   and the key's offset and type from the DCB. */

enum
{
    BGC_KEY_INT, BGC_KEY_DWORD, BGC_KEY_WORD, BGC_KEY_SHORT,
    BGC_KEY_BYTE, BGC_KEY_SBYTE, BGC_KEY_FLOAT, BGC_KEY_STRING
} ;

/* Sorts elements of element_size bytes, ascending by the key at key_offset,
   with qsort. A BGC_KEY_STRING key is a string id, which string_get turns into
   its text. Returns 0 for an unknown key type. */
extern int  bgc_sort( void * data, int key_offset, int key_type, int element_size, int elements,
                      const char * ( * string_get )( int id ) ) ;

/* QUICKSORT: count elements of element_size bytes, ascending by a key of
   key_size bytes at key_offset: 1 (byte), 2 (word), or 4 (int if key_type is
   0, float if it is 1). */
extern void bgc_quicksort( void * data, int element_size, int count, int key_offset, int key_size, int key_type ) ;

#endif
