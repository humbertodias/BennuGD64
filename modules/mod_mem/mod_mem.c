/*
 *  Copyright © 2006-2013 SplinterGU (Fenix/Bennugd)
 *  Copyright © 2002-2006 Fenix Team (Fenix)
 *  Copyright © 1999-2002 José Luis Cebrián Pagüe (Fenix)
 *
 *  This file is part of Bennu - Game Development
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

#include <stdint.h>
#include <limits.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bgddl.h"
#include "bgd_handles.h"
#include "bgd_lowmem.h"
#include "bgd_platform.h"
#include "bgc_mem.h"

/*
 * Dynamic memory
 */

/* The memory functions return int (module ABI): sizes above INT_MAX bytes are clamped to INT_MAX */

static int modmem_memory_free( INSTANCE * my, intptr_t * params )
{
    return bgc_mem_available() ;
}

static int modmem_memory_total( INSTANCE * my, intptr_t * params )
{
    return bgc_mem_total() ;
}

static int modmem_memcmp( INSTANCE * my, intptr_t * params )
{
    return bgc_mem_cmp( bgd_ptr( params[0] ), bgd_ptr( params[1] ), params[2] ) ;
}

/**
 * @brief Copies bytes from one block of memory to another; the blocks may overlap.
 * @param target Address or handle of the block to write
 * @param source Address or handle of the block to copy
 * @param size Number of bytes
 * @return 1
 */
static int modmem_memmove( INSTANCE * my, intptr_t * params )
{
    bgc_mem_move( bgd_ptr( params[0] ), bgd_ptr( params[1] ), params[2] ) ;
    return 1 ;
}

/**
 * @brief Copies bytes from one block of memory to another that does not overlap it.
 * @param target Address or handle of the block to write
 * @param source Address or handle of the block to copy
 * @param size Number of bytes
 * @return 1
 */
static int modmem_memcopy( INSTANCE * my, intptr_t * params )
{
    bgc_mem_copy( bgd_ptr( params[0] ), bgd_ptr( params[1] ), params[2] ) ;
    return 1 ;
}

/**
 * @brief Fills memory with a byte value.
 * @param target Address or handle of the block to fill
 * @param value Value of each byte
 * @param count Number of bytes
 * @return 1
 */
static int modmem_memset( INSTANCE * my, intptr_t * params )
{
    bgc_mem_set( bgd_ptr( params[0] ), params[1], params[2] ) ;
    return 1 ;
}

/**
 * @brief Fills memory with a word (16-bit) value.
 * @param target Address or handle of the block to fill
 * @param value Value of each word
 * @param count Number of words, not bytes
 * @return 1
 */
static int modmem_memsetw( INSTANCE * my, intptr_t * params )
{
    bgc_mem_setw( bgd_ptr( params[0] ), params[1], params[2] ) ;
    return 1 ;
}

/**
 * @brief Fills memory with an int (32-bit) value.
 * @param target Address or handle of the block to fill
 * @param value Value of each int
 * @param count Number of ints, not bytes
 * @return 1
 */
static int modmem_memseti( INSTANCE * my, intptr_t * params )
{
    bgc_mem_seti( bgd_ptr( params[0] ), params[1], params[2] ) ;
    return 1 ;
}

/*
 * Blocks come from the low-memory allocator, the same one that holds script
 * variables, and are returned as script addresses (bgd_vm_addr): the
 * interpreter can then index and dereference them like any other pointer.
 * 'P' parameters reach these functions already turned into host addresses
 * (see vm_sysproc_params); bgd_vm_ptr leaves a host address unchanged.
 */

/**
 * @brief Allocates memory for a number of elements, filled with zeros.
 * @param count Number of elements
 * @param size Size of each element, in bytes
 * @return Pointer to the block; 0 if it could not be allocated
 */
static int modmem_calloc( INSTANCE * my, intptr_t * params )
{
    if ( params[0] <= 0 || params[1] <= 0 || params[0] > INT32_MAX / params[1] ) return 0 ;
    return ( int ) bgd_vm_addr( bgd_low_calloc( ( size_t ) params[0] * ( size_t ) params[1] ) ) ;
}

/**
 * @brief Allocates memory; its content is undefined.
 * @param size Size in bytes
 * @return Pointer to the block; 0 if it could not be allocated
 */
static int modmem_alloc( INSTANCE * my, intptr_t * params )
{
    if ( params[0] <= 0 ) return 0 ;
    return ( int ) bgd_vm_addr( bgd_low_malloc( ( size_t ) params[0] ) ) ;
}

/**
 * @brief Changes the size of a block from ALLOC, CALLOC or REALLOC, keeping its content up to the smaller size.
 * @param block Pointer to the block, or 0 to allocate a new one
 * @param size New size in bytes
 * @return Pointer to the resized block, which replaces the old one; 0 if it could not be resized, leaving the old block as it was
 */
static int modmem_realloc( INSTANCE * my, intptr_t * params )
{
    if ( params[1] < 0 ) return 0 ;
    return ( int ) bgd_vm_addr( bgd_low_realloc( bgd_vm_ptr( params[0] ), ( size_t ) params[1] ) ) ;
}

/**
 * @brief Frees a block from ALLOC, CALLOC or REALLOC.
 * @param block Pointer to the block
 * @return 1
 */
static int modmem_free( INSTANCE * my, intptr_t * params )
{
    bgd_low_free( bgd_vm_ptr( params[0] ) ) ;
    return 1 ;
}

/* ----------------------------------------------------------------- */
/* exports                                                           */
/* ----------------------------------------------------------------- */

#include "mod_mem_exports.h"

/* ----------------------------------------------------------------- */
