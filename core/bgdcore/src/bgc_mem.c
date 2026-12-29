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

/* mod_mem's functions on memory (modules/mod_mem/mod_mem.c), moved here
   unchanged except for taking plain pointers and values. */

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

#include "bgd_platform.h"
#include "bgc_mem.h"

/* The memory functions return int (module ABI): sizes above INT_MAX bytes are clamped to INT_MAX */
#define MEM_CLAMP( v )  ( ( uint64_t )( v ) > INT_MAX ? INT_MAX : ( int )( v ) )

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

int bgc_mem_available( void )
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
int bgc_mem_total( void )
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

int bgc_mem_cmp( const void * a, const void * b, int size )
{
    return memcmp( a, b, size ) ;
}

void bgc_mem_move( void * dst, const void * src, int size )
{
    memmove( dst, src, size ) ;
}

void bgc_mem_copy( void * dst, const void * src, int size )
{
    memcpy( dst, src, size ) ;
}

void bgc_mem_set( void * dst, int value, int size )
{
    memset( dst, value, size ) ;
}

void bgc_mem_setw( void * dst, int value, int count )
{
    uint16_t * ptr = ( uint16_t * ) dst ;
    const uint16_t b = value ;
    int n ;

    for ( n = count ; n ; n-- ) *ptr++ = b ;
}

void bgc_mem_seti( void * dst, int value, int count )
{
    uint32_t * ptr = ( uint32_t * ) dst ;
    const uint32_t b = value ;
    int n ;

    for ( n = count ; n ; n-- ) *ptr++ = b ;
}
