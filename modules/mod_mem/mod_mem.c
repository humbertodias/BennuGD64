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

/* WIN32 INCLUDES (Original Xbox defines WIN32 for nxdk, but has no MEMORYSTATUS) */
#if defined(WIN32) && !defined(TARGET_XBOX)
#include <windows.h>
#include <winbase.h>
#include <windef.h>
#endif

/* BeOS INCLUDES */
#ifdef TARGET_BEOS
#include <unistd.h>
#include <sys/utsname.h>
#include <sys/types.h>
#include <ctype.h>
#include <be/kernel/OS.h>
#endif

/* LINUX INCLUDES */
#ifdef TARGET_LINUX
#include <unistd.h>
#include <sys/sysinfo.h>
#include <sys/utsname.h>
#include <ctype.h>
#define KERNELC_V_1 2
#define KERNELC_V_2 3
#define KERNELC_V_3 16
#endif

/* ANDROID INCLUDES */
#ifdef TARGET_ANDROID
#include <linux/sysinfo.h>
#include <sys/sysinfo.h>
#endif

#ifdef TARGET_PANDORA
#include <sys/sysinfo.h>
#endif

/* Mac OS X INCLUDES */
#ifdef TARGET_MAC
#include <unistd.h>
#include <sys/utsname.h>
#include <ctype.h>
#endif

/* BSD INCLUDES */
#ifdef TARGET_BSD
#include <unistd.h>
#include <sys/utsname.h>
#include <ctype.h>
#endif

#include "bgddl.h"
#include "bgd_handles.h"
#include "bgd_lowmem.h"
#include "bgd_platform.h"

/*
 * Dynamic memory
 */

/* The memory functions return int (module ABI): sizes above INT_MAX bytes are clamped to INT_MAX */
#define MEM_CLAMP( v )  ( ( uint64_t )( v ) > INT_MAX ? INT_MAX : ( int )( v ) )

/* Linux utility function */

#ifdef TARGET_LINUX
static int kernel_version_type( void )
{
    struct utsname sysinf;
    int kernel_v[3];
    int i, t, fv = 0;

    if ( uname( &sysinf ) == -1 )
        return -1;

    bzero(( int* )kernel_v, sizeof( int )*3 );

    for ( i = 0, t = 0; i <= 2; i++ )
    {
        if ( sysinf.release[t] )
        {
            kernel_v[i] = atoi( &sysinf.release[t] );
            while ( sysinf.release[++t] && sysinf.release[t] != '.' )
                ;
            t++;
        }
    }

    if ( !fv && kernel_v[0] > KERNELC_V_1 ) fv = 1;
    if ( !fv && kernel_v[0] < KERNELC_V_1 ) fv = 2;
    if ( !fv && kernel_v[1] > KERNELC_V_2 ) fv = 1;
    if ( !fv && kernel_v[1] < KERNELC_V_2 ) fv = 2;
    if ( !fv && kernel_v[2] > KERNELC_V_3 ) fv = 1;
    if ( !fv && kernel_v[2] < KERNELC_V_3 ) fv = 2;

    return fv;
}
#endif

/**
 * @brief The free physical memory of the system, for information only.
 * @return Free memory in bytes, at most 2147483647 (0x7FFFFFFF): larger amounts are reported as that value; -1 if the system does not answer; 0 on systems where the module cannot tell, such as macOS
 */
static int modmem_memory_free( INSTANCE * my, intptr_t * params )
{
#if defined(WIN32) && !defined(TARGET_XBOX)
    MEMORYSTATUS mem ;
    GlobalMemoryStatus( &mem ) ;
    return MEM_CLAMP( mem.dwAvailPhys ) ;

#elif defined(TARGET_BEOS)
    system_info info;
    get_system_info( &info );
    return MEM_CLAMP( ( uint64_t ) B_PAGE_SIZE * ( info.max_pages - info.used_pages ) );

#elif defined(TARGET_ANDROID) || defined(TARGET_PANDORA)
    struct sysinfo meminf;
    if ( sysinfo( &meminf ) == -1 ) return -1;
    return MEM_CLAMP( ( uint64_t ) meminf.freeram * meminf.mem_unit );

#elif !defined(BGD_NO_SYSINFO_MEM)
    /* Linux and other Unix (?) */
    struct sysinfo meminf;
    int fv;

    if ( sysinfo( &meminf ) == -1 ) return -1;

    if ( !( fv = kernel_version_type() ) ) return -1;

    if ( fv == 1 )
        return MEM_CLAMP( ( uint64_t ) meminf.freeram * meminf.mem_unit );
    else
        return MEM_CLAMP( meminf.freeram );

    return -1;

#else
    return 0; //TODO

#endif
}

/**
 * @brief The total physical memory of the system.
 * @return Total memory in bytes, at most 2147483647 (0x7FFFFFFF): larger amounts are reported as that value; -1 if the system does not answer; 0 on systems where the module cannot tell, such as macOS
 */
static int modmem_memory_total( INSTANCE * my, intptr_t * params )
{
#if defined(WIN32) && !defined(TARGET_XBOX)
    MEMORYSTATUS mem ;
    GlobalMemoryStatus( &mem ) ;
    return MEM_CLAMP( mem.dwTotalPhys ) ;

#elif defined(TARGET_BEOS)
    system_info info;
    get_system_info( &info );
    return MEM_CLAMP( ( uint64_t ) B_PAGE_SIZE * ( info.max_pages ) );

#elif defined(TARGET_ANDROID) || defined(TARGET_PANDORA)
    struct sysinfo meminf;
    if ( sysinfo( &meminf ) == -1 ) return -1;
    return MEM_CLAMP( ( uint64_t ) meminf.totalram * meminf.mem_unit );

#elif !defined(BGD_NO_SYSINFO_MEM)
    /* Linux and other Unix (?) */
    struct sysinfo meminf;
    int fv;

    if ( sysinfo( &meminf ) == -1 ) return -1;

    if ( !( fv = kernel_version_type() ) ) return -1;

    if ( fv == 1 )
        return MEM_CLAMP( ( uint64_t ) meminf.totalram * meminf.mem_unit );
    else
        return MEM_CLAMP( meminf.totalram );

    return -1;

#else
    return 0; //TODO

#endif
}

/**
 * @brief Compares two blocks of memory byte by byte.
 * @param block1 Address or handle of the first block
 * @param block2 Address or handle of the second block
 * @param size Number of bytes to compare
 * @return 0 if they are equal; less than 0 if at the first differing byte the first block has the lower value, greater than 0 if the higher
 */
static int modmem_memcmp( INSTANCE * my, intptr_t * params )
{
    return ( memcmp( bgd_ptr( params[0] ), bgd_ptr( params[1] ), params[2] ) ) ;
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
    memmove( bgd_ptr( params[0] ), bgd_ptr( params[1] ), params[2] ) ;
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
    memcpy( bgd_ptr( params[0] ), bgd_ptr( params[1] ), params[2] ) ;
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
    memset( bgd_ptr( params[0] ), params[1], params[2] ) ;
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
    uint16_t * ptr = ( uint16_t * ) bgd_ptr( params[0] ) ;
    const uint16_t b = params[1] ;
    int n ;

    for ( n = params[2] ; n ; n-- ) *ptr++ = b ;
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
    uint32_t * ptr = ( uint32_t * ) bgd_ptr( params[0] ) ;
    const uint32_t b = params[1] ;
    int n ;

    for ( n = params[2] ; n ; n-- ) *ptr++ = b ;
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
