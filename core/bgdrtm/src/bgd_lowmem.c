/*
 * Language-visible buffers (globals/locals/privates/publics) must live in the
 * low 32-bit address space on LP64: Bennu POINTER values are still 4 bytes.
 *
 * Hosts that cannot map below 4 GiB use one arena with a 4 GiB aligned base
 * instead; script pointers into it are offsets (see bgd_lowmem.h).
 */

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#if defined(__linux__) && defined(__x86_64__) && !defined(TARGET_PS4) && !defined(TARGET_PS5)
#include <sys/mman.h>
#include <unistd.h>
#endif
#ifdef TARGET_PS4
#include "bgd_lowmem_ps4.h"
#endif
#ifdef TARGET_PS5
#include "bgd_lowmem_ps5.h"
#endif

#include "bgd_lowmem.h"

/* -------------------------------------------------------------------------- */
/* Arena for LP64 hosts without a way to map below 4 GiB                       */
/* -------------------------------------------------------------------------- */

#if UINTPTR_MAX > 0xffffffffu && ( defined(__APPLE__) || defined(__linux__) || defined(__FreeBSD__) ) \
    && !( defined(__linux__) && defined(__x86_64__) ) \
    && !defined(TARGET_PS4) && !defined(TARGET_PS5) && !defined(TARGET_SWITCH) && !defined(__EMSCRIPTEN__)
#define BGD_LOW_ARENA 1
#endif

uintptr_t bgd_low_arena_base = 0;

#ifdef BGD_LOW_ARENA

#include <sys/mman.h>
#include <pthread.h>

#ifndef MAP_ANONYMOUS
#define MAP_ANONYMOUS MAP_ANON
#endif
#ifndef MAP_NORESERVE
#define MAP_NORESERVE 0
#endif

#define BGD_ARENA_ALIGN      ( ( uintptr_t ) 1 << 32 )
#define BGD_ARENA_MAGIC      0x32414C42u /* 'BLA2' */
#define BGD_ARENA_MAGIC_FREE 0x46414C42u /* 'BLAF' */
#define BGD_ARENA_SMALL_STEP 16
#define BGD_ARENA_SMALL_MAX  1024        /* sizes 16..1024 in steps of 16 */
#define BGD_ARENA_NCLASSES   ( BGD_ARENA_SMALL_MAX / BGD_ARENA_SMALL_STEP + 21 ) /* + 2^11..2^31 */

typedef struct
{
    uint32_t magic;
    uint32_t cls;
    uint64_t size;   /* usable bytes after this header */
} bgd_arena_hdr;     /* 16 bytes: keeps blocks 16-byte aligned */

static pthread_mutex_t arena_lock = PTHREAD_MUTEX_INITIALIZER;
static int             arena_state = 0;   /* 0 untried, 1 ready, -1 unavailable */
static uintptr_t       arena_bump;        /* next free offset */
static bgd_arena_hdr * arena_free[BGD_ARENA_NCLASSES];

static int arena_init( void )
{
    size_t span = BGD_ARENA_ALIGN + BGD_LOW_ARENA_SIZE;
    uint8_t * map = mmap( NULL, span, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0 );
    uintptr_t start, base, end;

    if ( map == MAP_FAILED ) return -1;

    start = ( uintptr_t ) map;
    end   = start + span;
    base  = ( start + BGD_ARENA_ALIGN - 1 ) & ~( BGD_ARENA_ALIGN - 1 );

    /* Keep only the aligned window. */
    if ( base > start ) munmap( map, base - start );
    if ( end > base + BGD_LOW_ARENA_SIZE ) munmap( ( void * )( base + BGD_LOW_ARENA_SIZE ), end - ( base + BGD_LOW_ARENA_SIZE ) );

    /* Pages below BGD_LOW_ARENA_MIN stay PROT_NONE as a guard. */
    if ( mprotect( ( void * )( base + BGD_LOW_ARENA_MIN ), BGD_LOW_ARENA_SIZE - BGD_LOW_ARENA_MIN, PROT_READ | PROT_WRITE ) != 0 )
    {
        munmap( ( void * ) base, BGD_LOW_ARENA_SIZE );
        return -1;
    }

    arena_bump = BGD_LOW_ARENA_MIN;
    bgd_low_arena_base = base;
    return 1;
}

static int arena_class( size_t size, size_t * class_size )
{
    int cls;
    size_t sz;

    if ( size <= BGD_ARENA_SMALL_MAX )
    {
        sz = ( size + BGD_ARENA_SMALL_STEP - 1 ) & ~( size_t )( BGD_ARENA_SMALL_STEP - 1 );
        if ( !sz ) sz = BGD_ARENA_SMALL_STEP;
        *class_size = sz;
        return ( int )( sz / BGD_ARENA_SMALL_STEP ) - 1;
    }

    cls = BGD_ARENA_SMALL_MAX / BGD_ARENA_SMALL_STEP;
    for ( sz = BGD_ARENA_SMALL_MAX * 2; sz < size; sz <<= 1 ) cls++;
    *class_size = sz;
    return cls;
}

/* Returns NULL when the arena is unavailable or full. */
static void * arena_alloc( size_t size, int zeroed )
{
    bgd_arena_hdr * hdr = NULL;
    size_t class_size;
    int cls;

    if ( size > BGD_LOW_ARENA_SIZE / 2 ) return NULL;

    pthread_mutex_lock( &arena_lock );

    if ( !arena_state ) arena_state = arena_init();
    if ( arena_state < 0 )
    {
        pthread_mutex_unlock( &arena_lock );
        return NULL;
    }

    cls = arena_class( size, &class_size );

    if ( arena_free[cls] )
    {
        hdr = arena_free[cls];
        arena_free[cls] = *( bgd_arena_hdr ** )( hdr + 1 );
    }
    else if ( arena_bump + sizeof( bgd_arena_hdr ) + class_size <= BGD_LOW_ARENA_SIZE )
    {
        hdr = ( bgd_arena_hdr * )( bgd_low_arena_base + arena_bump );
        arena_bump += sizeof( bgd_arena_hdr ) + class_size;
        hdr->cls  = ( uint32_t ) cls;
        hdr->size = class_size;
    }

    if ( hdr ) hdr->magic = BGD_ARENA_MAGIC;

    pthread_mutex_unlock( &arena_lock );

    if ( !hdr ) return NULL;
    if ( zeroed ) memset( hdr + 1, 0, size );
    return hdr + 1;
}

static int arena_owns( const void * ptr )
{
    uintptr_t off = ( uintptr_t ) ptr - bgd_low_arena_base;
    return bgd_low_arena_base && off >= BGD_LOW_ARENA_MIN + sizeof( bgd_arena_hdr ) && off < BGD_LOW_ARENA_SIZE;
}

static void arena_release( void * ptr )
{
    bgd_arena_hdr * hdr = ( ( bgd_arena_hdr * ) ptr ) - 1;

    pthread_mutex_lock( &arena_lock );
    if ( hdr->magic == BGD_ARENA_MAGIC && hdr->cls < BGD_ARENA_NCLASSES )
    {
        hdr->magic = BGD_ARENA_MAGIC_FREE;
        *( bgd_arena_hdr ** )( hdr + 1 ) = arena_free[hdr->cls];
        arena_free[hdr->cls] = hdr;
    }
    pthread_mutex_unlock( &arena_lock );
}

#endif /* BGD_LOW_ARENA */

/* -------------------------------------------------------------------------- */

#define BGD_LOW_MAGIC_MMAP   0x324D4C42u /* 'BLM2' */
#define BGD_LOW_MAGIC_HEAP   0x32484C42u /* 'BLH2' */

typedef struct
{
    uint32_t magic;
    uint32_t total;
} bgd_low_hdr;

static void * bgd_low_alloc( size_t size, int zeroed )
{
    size_t total;
    bgd_low_hdr * hdr;
    void * map = NULL;

    if ( size > ( size_t )0x7fffffff - sizeof( bgd_low_hdr ) ) return NULL;

    total = sizeof( bgd_low_hdr ) + size;

#ifdef BGD_LOW_ARENA
    map = arena_alloc( size, zeroed );
    if ( map ) return map;
    map = NULL;
#endif

#if defined(__linux__) && defined(__x86_64__) && !defined(TARGET_PS4) && !defined(TARGET_PS5)
    {
        size_t page = ( size_t ) sysconf( _SC_PAGESIZE );
        size_t mapped = ( total + page - 1 ) & ~( page - 1 );

        map = mmap( NULL, mapped, PROT_READ | PROT_WRITE,
                    MAP_PRIVATE | MAP_ANONYMOUS | MAP_32BIT, -1, 0 );
        if ( map != MAP_FAILED )
        {
            hdr = ( bgd_low_hdr * ) map;
            hdr->magic = BGD_LOW_MAGIC_MMAP;
            hdr->total = ( uint32_t ) mapped;
            if ( zeroed ) memset( hdr + 1, 0, size );
            return hdr + 1;
        }
    }
#elif (defined(TARGET_PS4) || defined(TARGET_PS5)) && defined(__x86_64__)
    {
        size_t page = 16384;
        size_t mapped = ( total + page - 1 ) & ~( page - 1 );

#if defined(TARGET_PS5)
        map = bgd_lowmem_ps5_map( mapped );
#else
        map = bgd_lowmem_ps4_map( mapped );
#endif
        if ( map )
        {
            hdr = ( bgd_low_hdr * ) map;
            hdr->magic = BGD_LOW_MAGIC_MMAP;
            hdr->total = ( uint32_t ) mapped;
            if ( zeroed ) memset( hdr + 1, 0, size );
            return hdr + 1;
        }
    }
#endif

    hdr = ( bgd_low_hdr * ) malloc( total );
    if ( !hdr ) return NULL;
#if (defined(TARGET_PS4) || defined(TARGET_PS5)) && defined(__x86_64__)
    if ( ( uintptr_t )( hdr + 1 ) + size - 1 > UINT32_MAX )
    {
        free( hdr );
        return NULL;
    }
#endif
    hdr->magic = BGD_LOW_MAGIC_HEAP;
    hdr->total = ( uint32_t ) total;
    if ( zeroed ) memset( hdr + 1, 0, size );
    return hdr + 1;
}

void * bgd_low_calloc( size_t size )
{
    return bgd_low_alloc( size, 1 );
}

void * bgd_low_malloc( size_t size )
{
    return bgd_low_alloc( size, 0 );
}

/* Usable bytes of a block from bgd_low_alloc; 0 when it is not one of ours. */
static size_t bgd_low_usable( void * ptr )
{
    bgd_low_hdr * hdr;

#ifdef BGD_LOW_ARENA
    if ( arena_owns( ptr ) )
    {
        bgd_arena_hdr * ahdr = ( ( bgd_arena_hdr * ) ptr ) - 1;
        return ahdr->magic == BGD_ARENA_MAGIC ? ( size_t ) ahdr->size : 0;
    }
#endif

    hdr = ( ( bgd_low_hdr * ) ptr ) - 1;
    if ( hdr->magic == BGD_LOW_MAGIC_HEAP
#if defined(__linux__) && defined(__x86_64__) || (defined(TARGET_PS4) || defined(TARGET_PS5)) && defined(__x86_64__)
         || hdr->magic == BGD_LOW_MAGIC_MMAP
#endif
       )
        return hdr->total - sizeof( bgd_low_hdr );

    return 0;
}

void * bgd_low_realloc( void * ptr, size_t size )
{
    size_t old;
    void * p;

    if ( !ptr ) return bgd_low_malloc( size );
    if ( !size )
    {
        bgd_low_free( ptr );
        return NULL;
    }

    old = bgd_low_usable( ptr );
    if ( !old ) return NULL;           /* not ours: leave it alone */
    if ( size <= old ) return ptr;     /* the block already has room */

    p = bgd_low_malloc( size );
    if ( !p ) return NULL;             /* old block stays valid, as with realloc */
    memcpy( p, ptr, old );
    bgd_low_free( ptr );
    return p;
}

void bgd_low_free( void * ptr )
{
    bgd_low_hdr * hdr;

    if ( !ptr ) return;

#ifdef BGD_LOW_ARENA
    if ( arena_owns( ptr ) )
    {
        arena_release( ptr );
        return;
    }
#endif

    hdr = ( ( bgd_low_hdr * ) ptr ) - 1;
    if ( hdr->magic == BGD_LOW_MAGIC_HEAP )
    {
        hdr->magic = 0;
        free( hdr );
        return;
    }

#if (defined(TARGET_PS4) || defined(TARGET_PS5)) && defined(__x86_64__)
    if ( hdr->magic == BGD_LOW_MAGIC_MMAP )
    {
        size_t total = hdr->total;
        hdr->magic = 0;
#if defined(TARGET_PS5)
        bgd_lowmem_ps5_unmap( hdr, total );
#else
        bgd_lowmem_ps4_unmap( hdr, total );
#endif
        return;
    }
#elif defined(__linux__) && defined(__x86_64__)
    if ( hdr->magic == BGD_LOW_MAGIC_MMAP )
    {
        size_t total = hdr->total;
        hdr->magic = 0;
        munmap( hdr, total );
        return;
    }
#endif

    /* Not allocated by us; ignore rather than crash. */
}
