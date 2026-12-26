/*
 * Allocate Bennu language-visible data in the low 32-bit address range.
 * Language POINTER/INT slots are still 4 bytes; real host pointers are 8.
 *
 * Where the host cannot map memory below 4 GiB (macOS arm64, where
 * __PAGEZERO covers it, and Linux hosts without MAP_32BIT), that data lives
 * instead in one arena whose base is 4 GiB aligned. Script pointers into it
 * are then 32-bit offsets from the base: the interpreter turns an address
 * into an offset with bgd_vm_addr() and an offset back into an address with
 * bgd_vm_ptr(). Since the base is 4 GiB aligned, truncating a real arena
 * address to 32 bits also gives its offset.
 */

#ifndef __BGD_LOWMEM_H
#define __BGD_LOWMEM_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void * bgd_low_calloc( size_t size );
void * bgd_low_malloc( size_t size );
void * bgd_low_realloc( void * ptr, size_t size );
void   bgd_low_free( void * ptr );

#if UINTPTR_MAX > 0xffffffffu

/* Offsets below BGD_LOW_ARENA_MIN are never handed out, so NULL, small
 * integers and the handles of bgd_handles.h are never taken for offsets.
 * Offsets stay below 2 GiB, so they read the same sign- or zero-extended. */
#define BGD_LOW_ARENA_MIN   ( ( uintptr_t ) 0x01000000u )
#define BGD_LOW_ARENA_SIZE  ( ( uintptr_t ) 0x80000000u )

/* Base of the arena; 0 when this host does not use one. */
extern uintptr_t bgd_low_arena_base;

/* Script value -> host address. Anything that is not an arena offset
 * (a real address, a handle, NULL) is returned unchanged. */
static inline void * bgd_vm_ptr( intptr_t v )
{
    if ( bgd_low_arena_base && ( uintptr_t ) v - BGD_LOW_ARENA_MIN < BGD_LOW_ARENA_SIZE - BGD_LOW_ARENA_MIN )
        return ( void * )( bgd_low_arena_base + ( uintptr_t ) v );
    return ( void * ) v;
}

/* Host address -> script value. Addresses outside the arena are returned
 * unchanged. */
static inline intptr_t bgd_vm_addr( const void * p )
{
    uintptr_t off = ( uintptr_t ) p - bgd_low_arena_base;
    if ( bgd_low_arena_base && off - BGD_LOW_ARENA_MIN < BGD_LOW_ARENA_SIZE - BGD_LOW_ARENA_MIN )
        return ( intptr_t ) off;
    return ( intptr_t ) p;
}

#else

#define bgd_vm_ptr( v )   ( ( void * )( intptr_t )( v ) )
#define bgd_vm_addr( p )  ( ( intptr_t )( p ) )

#endif

#ifdef __cplusplus
}
#endif

#endif
