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

/*
 * The straight-line instructions of the bytecode interpreter, as macros. Each
 * VMOP_<NAME>( A ) runs one instruction on instance r with argument A (the
 * word after the opcode; 0 for one-word instructions). It does not touch the
 * instruction pointer: the caller moves to the next instruction. VMOP_TABLE
 * (vm_optable.h) lists every opcode that has one.
 *
 * interpreter.c expands VMOP_TABLE into the cases of its dispatch loop. The
 * native backend (doc/native.md) emits the same macros, one per instruction,
 * so both run exactly the same code. Instructions that jump, call, wait or
 * leave stay in interpreter.c and in the backend's own templates.
 *
 * The macros expect, in scope: INSTANCE * r, INSTANCE * i, SYSPROC * p, int n,
 * char * str, char buffer[16] and int status (scratch variables), and
 * BGD_TRACE and BGD_SYSCALL (debugger/mode.h, interpreter.c).
 */

#ifndef __VM_OPS_H
#define __VM_OPS_H

#include <stdint.h>
#include <string.h>

#ifndef BGD_SYSCALL
#define BGD_SYSCALL(r,p,id) ((p)->func(r,(r)->stack_ptr))
#endif

/* Script pointers may be arena offsets (see bgd_lowmem.h): turn the pointer
 * parameters of a system function into host addresses before calling it.
 * 'P' is a pointer; 'V' is a variable address followed by the address of its
 * type descriptors ('+') and their count ('+'). */
static inline void vm_sysproc_params( const SYSPROC * p, intptr_t * params )
{
#if UINTPTR_MAX > 0xffffffffu
    const char * t;
    int n;

    if ( !bgd_low_arena_base || !p->paramtypes ) return;

    for ( t = p->paramtypes, n = 0; *t && n < p->params; t++, n++ )
    {
        if ( *t == 'P' )
            params[n] = ( intptr_t ) bgd_vm_ptr( params[n] );
        else if ( *t == 'V' )
        {
            params[n] = ( intptr_t ) bgd_vm_ptr( params[n] );
            if ( n + 1 < p->params ) params[n + 1] = ( intptr_t ) bgd_vm_ptr( params[n + 1] );
        }
    }
#endif
}

/* LP64: stack slots are intptr_t. Language ints/floats are still 32-bit.
 * Signed loads must sign-extend; float/unsigned bit-patterns must zero-extend. */
static inline float stack_get_f( intptr_t v )
{
    uint32_t bits = ( uint32_t ) v ;
    float f ;
    memcpy( &f, &bits, sizeof( f ) ) ;
    return f ;
}

static inline intptr_t stack_from_f( float f )
{
    uint32_t bits ;
    memcpy( &bits, &f, sizeof( bits ) ) ;
    return ( intptr_t ) bits ;
}

static inline intptr_t stack_from_i32( int32_t v )
{
    return ( intptr_t ) v ;
}

static inline intptr_t stack_from_u32( uint32_t v )
{
    return ( intptr_t ) v ;
}


/* Stack manipulation */
#define VMOP_DUP( A ) do { \
    *r->stack_ptr = r->stack_ptr[-1] ;                       \
    r->stack_ptr++;                                          \
} while ( 0 )

#define VMOP_PUSH( A ) do { \
    *r->stack_ptr++ = ( A ) ;                                \
} while ( 0 )

#define VMOP_POP( A ) do { \
    r->stack_ptr-- ;                                         \
} while ( 0 )

#define VMOP_INDEX( A ) do { \
    r->stack_ptr[-1] += ( A ) ;                              \
} while ( 0 )

#define VMOP_ARRAY( A ) do { \
    r->stack_ptr[-2] += ( ( A ) * r->stack_ptr[-1] ) ;       \
    r->stack_ptr-- ;                                         \
} while ( 0 )

#define VMOP_SYSCALL( A ) do { \
    p = sysproc_get( ( A ) ) ;                                               \
    if ( !p )                                                                \
    {                                                                        \
        const char * pname = sysproc_name( ( A ) );                          \
        fprintf( stderr, "ERROR: Runtime error in %s(%d) - Unknown system function (%d %s) [sysproc_table=%u]\n", r->proc->name, LOCDWORD( r, PROCESS_ID ), ( A ), pname ? pname : "?", dcb.data.NSysProcsCodes ) ;\
        BGD_TRACE(editor_fault(r, "Unknown system function"));               \
        exit( 0 );                                                           \
    }                                                                        \
                                                                             \
    r->stack_ptr -= p->params ;                                              \
    vm_sysproc_params( p, r->stack_ptr );                                    \
    {                                                                        \
        int result = BGD_SYSCALL(r, p, ( A ));                               \
        /* Float results are bit-patterns in the low 32 bits; zero-extend    \
         * so sign-extension does not corrupt later integer math. */         \
        if ( p->type == TYPE_FLOAT )                                         \
            *r->stack_ptr = ( intptr_t )( uint32_t ) result ;                \
        else                                                                 \
            *r->stack_ptr = ( intptr_t ) result ;                            \
    }                                                                        \
    r->stack_ptr++ ;                                                         \
} while ( 0 )

#define VMOP_SYSPROC( A ) do { \
    p = sysproc_get( ( A ) ) ;                                               \
    if ( !p )                                                                \
    {                                                                        \
        const char * pname = sysproc_name( ( A ) );                          \
        fprintf( stderr, "ERROR: Runtime error in %s(%d) - Unknown system process (%d %s) [sysproc_table=%u]\n", r->proc->name, LOCDWORD( r, PROCESS_ID ), ( A ), pname ? pname : "?", dcb.data.NSysProcsCodes ) ;\
        BGD_TRACE(editor_fault(r, "Unknown system process"));                \
        exit( 0 );                                                           \
    }                                                                        \
    r->stack_ptr -= p->params ;                                              \
    vm_sysproc_params( p, r->stack_ptr );                                    \
    BGD_SYSCALL(r, p, ( A ));                                                \
} while ( 0 )


/* Access to variables address */
#define VMOP_PRIVATE( A ) do { \
    *r->stack_ptr++ = bgd_vm_addr( & PRIDWORD( r, ( A ) ) ); \
} while ( 0 )

#define VMOP_PUBLIC( A ) do { \
    *r->stack_ptr++ = bgd_vm_addr( & PUBDWORD( r, ( A ) ) ) ; \
} while ( 0 )

#define VMOP_LOCAL( A ) do { \
    *r->stack_ptr++ = bgd_vm_addr( & LOCDWORD( r, ( A ) ) ) ; \
} while ( 0 )

#define VMOP_GLOBAL( A ) do { \
    *r->stack_ptr++ = bgd_vm_addr( & GLODWORD( ( A ) ) ) ;   \
} while ( 0 )

#define VMOP_REMOTE( A ) do { \
    i = instance_get( r->stack_ptr[-1] ) ;                                   \
    if ( !i )                                                                \
    {                                                                        \
        fprintf( stderr, "ERROR: Runtime error in %s(%d) - Process %d not active\n", r->proc->name, LOCDWORD( r, PROCESS_ID ), r->stack_ptr[-1] ) ;\
        BGD_TRACE(editor_fault(r, "Process not active"));                    \
        exit( 0 );                                                           \
    }                                                                        \
    else                                                                     \
        r->stack_ptr[-1] = bgd_vm_addr( & LOCDWORD( i, ( A ) ) ) ;           \
} while ( 0 )

#define VMOP_REMOTE_PUBLIC( A ) do { \
    i = instance_get( r->stack_ptr[-1] ) ;                                   \
    if ( !i )                                                                \
    {                                                                        \
        fprintf( stderr, "ERROR: Runtime error in %s(%d) - Process %d not active\n", r->proc->name, LOCDWORD( r, PROCESS_ID ), r->stack_ptr[-1] ) ;\
        BGD_TRACE(editor_fault(r, "Process not active"));                    \
        exit( 0 );                                                           \
    }                                                                        \
    else                                                                     \
        r->stack_ptr[-1] = bgd_vm_addr( & PUBDWORD( i, ( A ) ) ) ;           \
} while ( 0 )


/* Access to variables DWORD type */
#define VMOP_GET_PRIV( A ) do { \
    *r->stack_ptr++ = stack_from_i32( PRIINT32( r, ( A ) ) ) ; \
} while ( 0 )

#define VMOP_GET_PRIV_FLOAT( A ) do { \
    *r->stack_ptr++ = stack_from_u32( PRIDWORD( r, ( A ) ) ) ; \
} while ( 0 )

#define VMOP_GET_PUBLIC( A ) do { \
    *r->stack_ptr++ = stack_from_i32( PUBINT32( r, ( A ) ) ) ; \
} while ( 0 )

#define VMOP_GET_PUBLIC_FLOAT( A ) do { \
    *r->stack_ptr++ = stack_from_u32( PUBDWORD( r, ( A ) ) ) ; \
} while ( 0 )

#define VMOP_GET_LOCAL( A ) do { \
    *r->stack_ptr++ = stack_from_i32( LOCINT32( r, ( A ) ) ) ; \
} while ( 0 )

#define VMOP_GET_LOCAL_FLOAT( A ) do { \
    *r->stack_ptr++ = stack_from_u32( LOCDWORD( r, ( A ) ) ) ; \
} while ( 0 )

#define VMOP_GET_GLOBAL( A ) do { \
    *r->stack_ptr++ = stack_from_i32( GLOINT32( ( A ) ) ) ;  \
} while ( 0 )

#define VMOP_GET_GLOBAL_FLOAT( A ) do { \
    *r->stack_ptr++ = stack_from_u32( GLODWORD( ( A ) ) ) ;  \
} while ( 0 )

#define VMOP_GET_REMOTE( A ) do { \
    i = instance_get( r->stack_ptr[-1] ) ;                                   \
    if ( !i )                                                                \
    {                                                                        \
        fprintf( stderr, "ERROR: Runtime error in %s(%d) - Process %d not active\n", r->proc->name, LOCDWORD( r, PROCESS_ID ), r->stack_ptr[-1] ) ;\
        BGD_TRACE(editor_fault(r, "Process not active"));                    \
        exit( 0 );                                                           \
    }                                                                        \
    else                                                                     \
        r->stack_ptr[-1] = stack_from_i32( LOCINT32( i, ( A ) ) ) ;          \
} while ( 0 )

#define VMOP_GET_REMOTE_FLOAT( A ) do { \
    i = instance_get( r->stack_ptr[-1] ) ;                                   \
    if ( !i )                                                                \
    {                                                                        \
        fprintf( stderr, "ERROR: Runtime error in %s(%d) - Process %d not active\n", r->proc->name, LOCDWORD( r, PROCESS_ID ), r->stack_ptr[-1] ) ;\
        BGD_TRACE(editor_fault(r, "Process not active"));                    \
        exit( 0 );                                                           \
    }                                                                        \
    else                                                                     \
        r->stack_ptr[-1] = stack_from_u32( LOCDWORD( i, ( A ) ) ) ;          \
} while ( 0 )

#define VMOP_GET_REMOTE_PUBLIC( A ) do { \
    i = instance_get( r->stack_ptr[-1] ) ;                                   \
    if ( !i )                                                                \
    {                                                                        \
        fprintf( stderr, "ERROR: Runtime error in %s(%d) - Process %d not active\n", r->proc->name, LOCDWORD( r, PROCESS_ID ), r->stack_ptr[-1] ) ;\
        BGD_TRACE(editor_fault(r, "Process not active"));                    \
        exit( 0 );                                                           \
    }                                                                        \
    else                                                                     \
        r->stack_ptr[-1] = stack_from_i32( PUBINT32( i, ( A ) ) ) ;          \
} while ( 0 )

#define VMOP_GET_REMOTE_PUBLIC_FLOAT( A ) do { \
    i = instance_get( r->stack_ptr[-1] ) ;                                   \
    if ( !i )                                                                \
    {                                                                        \
        fprintf( stderr, "ERROR: Runtime error in %s(%d) - Process %d not active\n", r->proc->name, LOCDWORD( r, PROCESS_ID ), r->stack_ptr[-1] ) ;\
        BGD_TRACE(editor_fault(r, "Process not active"));                    \
        exit( 0 );                                                           \
    }                                                                        \
    else                                                                     \
        r->stack_ptr[-1] = stack_from_u32( PUBDWORD( i, ( A ) ) ) ;          \
} while ( 0 )

#define VMOP_PTR( A ) do { \
    r->stack_ptr[-1] = stack_from_i32( *( int32_t * )bgd_vm_ptr( r->stack_ptr[-1] ) ) ;\
} while ( 0 )

#define VMOP_PTR_UNSIGNED( A ) do { \
    r->stack_ptr[-1] = stack_from_u32( *( uint32_t * )bgd_vm_ptr( r->stack_ptr[-1] ) ) ;\
} while ( 0 )


/* Access to variables STRING type */
#define VMOP_PUSH_STRING( A ) do { \
    *r->stack_ptr++ = ( A );                                 \
    string_use( r->stack_ptr[-1] );                          \
} while ( 0 )

#define VMOP_GET_PRIV_STRING( A ) do { \
    *r->stack_ptr++ = PRIDWORD( r, ( A ) ) ;                 \
    string_use( r->stack_ptr[-1] );                          \
} while ( 0 )

#define VMOP_GET_PUBLIC_STRING( A ) do { \
    *r->stack_ptr++ = PUBDWORD( r, ( A ) ) ;                 \
    string_use( r->stack_ptr[-1] );                          \
} while ( 0 )

#define VMOP_GET_LOCAL_STRING( A ) do { \
    *r->stack_ptr++ = LOCDWORD( r, ( A ) ) ;                 \
    string_use( r->stack_ptr[-1] );                          \
} while ( 0 )

#define VMOP_GET_GLOBAL_STRING( A ) do { \
    *r->stack_ptr++ = GLODWORD( ( A ) ) ;                    \
    string_use( r->stack_ptr[-1] );                          \
} while ( 0 )

#define VMOP_GET_REMOTE_STRING( A ) do { \
    i = instance_get( r->stack_ptr[-1] ) ;                                   \
    if ( !i )                                                                \
    {                                                                        \
        fprintf( stderr, "ERROR: Runtime error in %s(%d) - Process %d not active\n", r->proc->name, LOCDWORD( r, PROCESS_ID ), r->stack_ptr[-1] ) ;\
        BGD_TRACE(editor_fault(r, "Process not active"));                    \
        exit( 0 );                                                           \
    }                                                                        \
    else                                                                     \
        r->stack_ptr[-1] = LOCDWORD( i, ( A ) ) ;                            \
    string_use( r->stack_ptr[-1] );                                          \
} while ( 0 )

#define VMOP_GET_REMOTE_PUBLIC_STRING( A ) do { \
    i = instance_get( r->stack_ptr[-1] );                                    \
    if ( !i )                                                                \
    {                                                                        \
        fprintf( stderr, "ERROR: Runtime error in %s(%d) - Process %d not active\n", r->proc->name, LOCDWORD( r, PROCESS_ID ), r->stack_ptr[-1] ) ;\
        BGD_TRACE(editor_fault(r, "Process not active"));                    \
        exit( 0 );                                                           \
    }                                                                        \
    else                                                                     \
        r->stack_ptr[-1] = PUBDWORD( i, ( A ) ) ;                            \
    string_use( r->stack_ptr[-1] );                                          \
} while ( 0 )

#define VMOP_STRING_PTR( A ) do { \
    r->stack_ptr[-1] = *( int32_t * )bgd_vm_ptr( r->stack_ptr[-1] ) ; \
    string_use( r->stack_ptr[-1] );                                   \
} while ( 0 )

#define VMOP_STRING_POP( A ) do { \
    string_discard( r->stack_ptr[-1] ) ;                     \
    r->stack_ptr-- ;                                         \
} while ( 0 )


/* Access to variables WORD type */
#define VMOP_WORD_GET_PRIV( A ) do { \
    *r->stack_ptr++ = PRIINT16( r, ( A ) ) ;                 \
} while ( 0 )

#define VMOP_WORD_GET_PRIV_UNSIGNED( A ) do { \
    *r->stack_ptr++ = PRIWORD( r, ( A ) ) ;                  \
} while ( 0 )

#define VMOP_WORD_GET_PUBLIC( A ) do { \
    *r->stack_ptr++ = PUBINT16( r, ( A ) ) ;                 \
} while ( 0 )

#define VMOP_WORD_GET_PUBLIC_UNSIGNED( A ) do { \
    *r->stack_ptr++ = PUBWORD( r, ( A ) ) ;                  \
} while ( 0 )

#define VMOP_WORD_GET_LOCAL( A ) do { \
    *r->stack_ptr++ = LOCINT16( r, ( A ) ) ;                 \
} while ( 0 )

#define VMOP_WORD_GET_LOCAL_UNSIGNED( A ) do { \
    *r->stack_ptr++ = LOCWORD( r, ( A ) ) ;                  \
} while ( 0 )

#define VMOP_WORD_GET_GLOBAL( A ) do { \
    *r->stack_ptr++ = GLOINT16( ( A ) ) ;                    \
} while ( 0 )

#define VMOP_WORD_GET_GLOBAL_UNSIGNED( A ) do { \
    *r->stack_ptr++ = GLOWORD( ( A ) ) ;                     \
} while ( 0 )

#define VMOP_WORD_GET_REMOTE( A ) do { \
    i = instance_get( r->stack_ptr[-1] ) ;                                   \
    if ( !i )                                                                \
    {                                                                        \
        fprintf( stderr, "ERROR: Runtime error in %s(%d) - Process %d not active\n", r->proc->name, LOCDWORD( r, PROCESS_ID ), r->stack_ptr[-1] ) ;\
        BGD_TRACE(editor_fault(r, "Process not active"));                    \
        exit( 0 );                                                           \
    }                                                                        \
    else                                                                     \
        r->stack_ptr[-1] = LOCINT16( i, ( A ) ) ;                            \
} while ( 0 )

#define VMOP_WORD_GET_REMOTE_UNSIGNED( A ) do { \
    i = instance_get( r->stack_ptr[-1] ) ;                                   \
    if ( !i )                                                                \
    {                                                                        \
        fprintf( stderr, "ERROR: Runtime error in %s(%d) - Process %d not active\n", r->proc->name, LOCDWORD( r, PROCESS_ID ), r->stack_ptr[-1] ) ;\
        BGD_TRACE(editor_fault(r, "Process not active"));                    \
        exit( 0 );                                                           \
    }                                                                        \
    else                                                                     \
        r->stack_ptr[-1] = LOCWORD( i, ( A ) ) ;                             \
} while ( 0 )

#define VMOP_WORD_GET_REMOTE_PUBLIC( A ) do { \
    i = instance_get( r->stack_ptr[-1] ) ;                                   \
    if ( !i )                                                                \
    {                                                                        \
        fprintf( stderr, "ERROR: Runtime error in %s(%d) - Process %d not active\n", r->proc->name, LOCDWORD( r, PROCESS_ID ), r->stack_ptr[-1] ) ;\
        BGD_TRACE(editor_fault(r, "Process not active"));                    \
        exit( 0 );                                                           \
    }                                                                        \
    else                                                                     \
        r->stack_ptr[-1] = PUBINT16( i, ( A ) ) ;                            \
} while ( 0 )

#define VMOP_WORD_GET_REMOTE_PUBLIC_UNSIGNED( A ) do { \
    i = instance_get( r->stack_ptr[-1] ) ;                                   \
    if ( !i )                                                                \
    {                                                                        \
        fprintf( stderr, "ERROR: Runtime error in %s(%d) - Process %d not active\n", r->proc->name, LOCDWORD( r, PROCESS_ID ), r->stack_ptr[-1] ) ;\
        BGD_TRACE(editor_fault(r, "Process not active"));                    \
        exit( 0 );                                                           \
    }                                                                        \
    else                                                                     \
        r->stack_ptr[-1] = PUBWORD( i, ( A ) ) ;                             \
} while ( 0 )

#define VMOP_WORD_PTR( A ) do { \
    r->stack_ptr[-1] = *( int16_t * )bgd_vm_ptr( r->stack_ptr[-1] ) ; \
} while ( 0 )

#define VMOP_WORD_PTR_UNSIGNED( A ) do { \
    r->stack_ptr[-1] = *( uint16_t * )bgd_vm_ptr( r->stack_ptr[-1] ) ; \
} while ( 0 )


/* Access to variables BYTE type */
#define VMOP_BYTE_GET_PRIV( A ) do { \
    *r->stack_ptr++ = PRIINT8( r, ( A ) ) ;                  \
} while ( 0 )

#define VMOP_BYTE_GET_PRIV_UNSIGNED( A ) do { \
    *r->stack_ptr++ = PRIBYTE( r, ( A ) ) ;                  \
} while ( 0 )

#define VMOP_BYTE_GET_PUBLIC( A ) do { \
    *r->stack_ptr++ = PUBINT8( r, ( A ) ) ;                  \
} while ( 0 )

#define VMOP_BYTE_GET_PUBLIC_UNSIGNED( A ) do { \
    *r->stack_ptr++ = PUBBYTE( r, ( A ) ) ;                  \
} while ( 0 )

#define VMOP_BYTE_GET_LOCAL( A ) do { \
    *r->stack_ptr++ = LOCINT8( r, ( A ) ) ;                  \
} while ( 0 )

#define VMOP_BYTE_GET_LOCAL_UNSIGNED( A ) do { \
    *r->stack_ptr++ = LOCBYTE( r, ( A ) ) ;                  \
} while ( 0 )

#define VMOP_BYTE_GET_GLOBAL( A ) do { \
    *r->stack_ptr++ = GLOINT8( ( A ) ) ;                     \
} while ( 0 )

#define VMOP_BYTE_GET_GLOBAL_UNSIGNED( A ) do { \
    *r->stack_ptr++ = GLOBYTE( ( A ) ) ;                     \
} while ( 0 )

#define VMOP_BYTE_GET_REMOTE( A ) do { \
    i = instance_get( r->stack_ptr[-1] ) ;                                   \
    if ( !i )                                                                \
    {                                                                        \
        fprintf( stderr, "ERROR: Runtime error in %s(%d) - Process %d not active\n", r->proc->name, LOCDWORD( r, PROCESS_ID ), r->stack_ptr[-1] ) ;\
        BGD_TRACE(editor_fault(r, "Process not active"));                    \
        exit( 0 );                                                           \
    }                                                                        \
    else                                                                     \
        r->stack_ptr[-1] = LOCINT8( i, ( A ) ) ;                             \
} while ( 0 )

#define VMOP_BYTE_GET_REMOTE_UNSIGNED( A ) do { \
    i = instance_get( r->stack_ptr[-1] ) ;                                   \
    if ( !i )                                                                \
    {                                                                        \
        fprintf( stderr, "ERROR: Runtime error in %s(%d) - Process %d not active\n", r->proc->name, LOCDWORD( r, PROCESS_ID ), r->stack_ptr[-1] ) ;\
        BGD_TRACE(editor_fault(r, "Process not active"));                    \
        exit( 0 );                                                           \
    }                                                                        \
    else                                                                     \
        r->stack_ptr[-1] = LOCBYTE( i, ( A ) ) ;                             \
} while ( 0 )

#define VMOP_BYTE_GET_REMOTE_PUBLIC( A ) do { \
    i = instance_get( r->stack_ptr[-1] ) ;                                   \
    if ( !i )                                                                \
    {                                                                        \
        fprintf( stderr, "ERROR: Runtime error in %s(%d) - Process %d not active\n", r->proc->name, LOCDWORD( r, PROCESS_ID ), r->stack_ptr[-1] ) ;\
        BGD_TRACE(editor_fault(r, "Process not active"));                    \
        exit( 0 );                                                           \
    }                                                                        \
    else                                                                     \
        r->stack_ptr[-1] = PUBINT8( i, ( A ) ) ;                             \
} while ( 0 )

#define VMOP_BYTE_GET_REMOTE_PUBLIC_UNSIGNED( A ) do { \
    i = instance_get( r->stack_ptr[-1] ) ;                                   \
    if ( !i )                                                                \
    {                                                                        \
        fprintf( stderr, "ERROR: Runtime error in %s(%d) - Process %d not active\n", r->proc->name, LOCDWORD( r, PROCESS_ID ), r->stack_ptr[-1] ) ;\
        BGD_TRACE(editor_fault(r, "Process not active"));                    \
        exit( 0 );                                                           \
    }                                                                        \
    else                                                                     \
        r->stack_ptr[-1] = PUBBYTE( i, ( A ) ) ;                             \
} while ( 0 )

#define VMOP_BYTE_PTR( A ) do { \
    r->stack_ptr[-1] = *(( int8_t * )bgd_vm_ptr( r->stack_ptr[-1] ) ) ; \
} while ( 0 )

#define VMOP_BYTE_PTR_UNSIGNED( A ) do { \
    r->stack_ptr[-1] = *(( uint8_t * )bgd_vm_ptr( r->stack_ptr[-1] ) ) ; \
} while ( 0 )


/* Floating point math */
#define VMOP_FLOAT_NEG( A ) do { \
    r->stack_ptr[-1] = stack_from_f( -stack_get_f( r->stack_ptr[-1] ) ) ; \
} while ( 0 )

#define VMOP_FLOAT_NOT( A ) do { \
    r->stack_ptr[-1] = stack_from_f( ( float ) !stack_get_f( r->stack_ptr[-1] ) ) ;\
} while ( 0 )

#define VMOP_FLOAT_ADD( A ) do { \
    r->stack_ptr[-2] = stack_from_f( stack_get_f( r->stack_ptr[-2] ) + stack_get_f( r->stack_ptr[-1] ) ) ;\
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_FLOAT_SUB( A ) do { \
    r->stack_ptr[-2] = stack_from_f( stack_get_f( r->stack_ptr[-2] ) - stack_get_f( r->stack_ptr[-1] ) ) ;\
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_FLOAT_MUL( A ) do { \
    r->stack_ptr[-2] = stack_from_f( stack_get_f( r->stack_ptr[-2] ) * stack_get_f( r->stack_ptr[-1] ) ) ;\
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_FLOAT_DIV( A ) do { \
    r->stack_ptr[-2] = stack_from_f( stack_get_f( r->stack_ptr[-2] ) / stack_get_f( r->stack_ptr[-1] ) ) ;\
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_FLOAT2INT( A ) do { \
    r->stack_ptr[-( A ) - 1] = ( intptr_t )( int32_t ) stack_get_f( r->stack_ptr[-( A ) - 1] ) ;\
} while ( 0 )

#define VMOP_INT2FLOAT( A ) do { \
    r->stack_ptr[-( A ) - 1] = stack_from_f( ( float )( int32_t ) r->stack_ptr[-( A ) - 1] ) ;\
} while ( 0 )

#define VMOP_INT2WORD( A ) do { \
    r->stack_ptr[-( A ) - 1] = ( intptr_t )( int32_t )( uint16_t )( int32_t ) r->stack_ptr[-( A ) - 1] ;\
} while ( 0 )

#define VMOP_INT2BYTE( A ) do { \
    r->stack_ptr[-( A ) - 1] = ( intptr_t )( int32_t )( uint8_t )( int32_t ) r->stack_ptr[-( A ) - 1] ;\
} while ( 0 )


/* Mathematical operations */
#define VMOP_NEG( A ) do { \
    r->stack_ptr[-1] = stack_from_i32( -( int32_t ) r->stack_ptr[-1] ) ; \
} while ( 0 )

#define VMOP_NEG_UNSIGNED( A ) do { \
    r->stack_ptr[-1] = stack_from_u32( -( uint32_t ) r->stack_ptr[-1] ) ; \
} while ( 0 )

#define VMOP_NOT( A ) do { \
    r->stack_ptr[-1] = !( r->stack_ptr[-1] ) ;               \
} while ( 0 )

#define VMOP_ADD( A ) do { \
    r->stack_ptr[-2] = stack_from_i32( ( int32_t ) r->stack_ptr[-2] + ( int32_t ) r->stack_ptr[-1] ) ;\
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_SUB( A ) do { \
    r->stack_ptr[-2] = stack_from_i32( ( int32_t ) r->stack_ptr[-2] - ( int32_t ) r->stack_ptr[-1] ) ;\
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_MUL_WORD( A ) do { \
    r->stack_ptr[-2] = stack_from_i32( ( int32_t ) r->stack_ptr[-2] * ( int32_t ) r->stack_ptr[-1] ) ;\
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_MUL_WORD_UNSIGNED( A ) do { \
    r->stack_ptr[-2] = stack_from_u32( ( uint32_t )r->stack_ptr[-2] * ( uint32_t )r->stack_ptr[-1] ) ;\
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_DIV_WORD( A ) do { \
    if ( r->stack_ptr[-1] == 0 )                                             \
    {                                                                        \
        fprintf( stderr, "ERROR: Runtime error in %s(%d) - Division by zero\n", r->proc->name, LOCDWORD( r, PROCESS_ID ) ) ;\
        BGD_TRACE(editor_fault(r, "Division by zero"));                      \
        exit( 0 );                                                           \
    }                                                                        \
    r->stack_ptr[-2] = stack_from_i32( ( int32_t ) r->stack_ptr[-2] / ( int32_t ) r->stack_ptr[-1] ) ;\
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_DIV_WORD_UNSIGNED( A ) do { \
    if ( r->stack_ptr[-1] == 0 )                                             \
    {                                                                        \
        fprintf( stderr, "ERROR: Runtime error in %s(%d) - Division by zero\n", r->proc->name, LOCDWORD( r, PROCESS_ID ) ) ;\
        BGD_TRACE(editor_fault(r, "Division by zero"));                      \
        exit( 0 );                                                           \
    }                                                                        \
    r->stack_ptr[-2] = stack_from_u32( ( uint32_t )r->stack_ptr[-2] / ( uint32_t )r->stack_ptr[-1] ) ;\
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_MOD_WORD( A ) do { \
    if ( r->stack_ptr[-1] == 0 )                                             \
    {                                                                        \
        fprintf( stderr, "ERROR: Runtime error in %s(%d) - Division by zero\n", r->proc->name, LOCDWORD( r, PROCESS_ID ) ) ;\
        BGD_TRACE(editor_fault(r, "Division by zero"));                      \
        exit( 0 );                                                           \
    }                                                                        \
    r->stack_ptr[-2] = stack_from_i32( ( int32_t ) r->stack_ptr[-2] % ( int32_t ) r->stack_ptr[-1] ) ;\
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_MOD_WORD_UNSIGNED( A ) do { \
    if ( r->stack_ptr[-1] == 0 )                                             \
    {                                                                        \
        fprintf( stderr, "ERROR: Runtime error in %s(%d) - Division by zero\n", r->proc->name, LOCDWORD( r, PROCESS_ID ) ) ;\
        BGD_TRACE(editor_fault(r, "Division by zero"));                      \
        exit( 0 );                                                           \
    }                                                                        \
    r->stack_ptr[-2] = stack_from_u32( ( uint32_t )r->stack_ptr[-2] % ( uint32_t )r->stack_ptr[-1] ) ;\
    r->stack_ptr-- ;                                                         \
} while ( 0 )


/* Bitwise operations */
#define VMOP_ROR( A ) do { \
    ( r->stack_ptr[-2] ) = (( int32_t )r->stack_ptr[-2] ) >> r->stack_ptr[-1] ;\
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_ROR_UNSIGNED( A ) do { \
    r->stack_ptr[-2] = (( uint32_t ) r->stack_ptr[-2] ) >> r->stack_ptr[-1] ;\
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_WORD_ROR( A ) do { \
    r->stack_ptr[-2] = (( int16_t ) r->stack_ptr[-2] ) >> r->stack_ptr[-1] ; \
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_WORD_ROR_UNSIGNED( A ) do { \
    r->stack_ptr[-2] = (( uint16_t ) r->stack_ptr[-2] ) >> r->stack_ptr[-1] ;\
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_BYTE_ROR( A ) do { \
    r->stack_ptr[-2] = (( int8_t ) r->stack_ptr[-2] >> r->stack_ptr[-1] ) ; \
    r->stack_ptr-- ;                                                        \
} while ( 0 )

#define VMOP_BYTE_ROR_UNSIGNED( A ) do { \
    r->stack_ptr[-2] = (( uint8_t ) r->stack_ptr[-2] ) >> r->stack_ptr[-1] ; \
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_ROL( A ) do { \
    ( r->stack_ptr[-2] ) = (( int32_t )r->stack_ptr[-2] ) << r->stack_ptr[-1] ;\
    r->stack_ptr-- ;                                                         \
} while ( 0 )


/* All the next ROL operations, don't could be necessaries, but well... */
#define VMOP_ROL_UNSIGNED( A ) do { \
    ( r->stack_ptr[-2] ) = ( uint32_t )( r->stack_ptr[-2] << r->stack_ptr[-1] );\
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_WORD_ROL( A ) do { \
    ( r->stack_ptr[-2] ) = (( int16_t )r->stack_ptr[-2] ) << r->stack_ptr[-1];\
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_WORD_ROL_UNSIGNED( A ) do { \
    ( r->stack_ptr[-2] ) = ( uint16_t )( r->stack_ptr[-2] << r->stack_ptr[-1] );\
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_BYTE_ROL( A ) do { \
    ( r->stack_ptr[-2] ) = (( int8_t )r->stack_ptr[-2] ) << r->stack_ptr[-1];\
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_BYTE_ROL_UNSIGNED( A ) do { \
    ( r->stack_ptr[-2] ) = ( uint8_t )( r->stack_ptr[-2] << r->stack_ptr[-1] );\
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_BAND( A ) do { \
    r->stack_ptr[-2] = stack_from_u32( ( uint32_t ) r->stack_ptr[-2] & ( uint32_t ) r->stack_ptr[-1] ) ;\
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_BOR( A ) do { \
    r->stack_ptr[-2] = stack_from_u32( ( uint32_t ) r->stack_ptr[-2] | ( uint32_t ) r->stack_ptr[-1] ) ;\
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_BXOR( A ) do { \
    r->stack_ptr[-2] = stack_from_u32( ( uint32_t ) r->stack_ptr[-2] ^ ( uint32_t ) r->stack_ptr[-1] ) ;\
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_BNOT( A ) do { \
    r->stack_ptr[-1] = stack_from_u32( ~( uint32_t ) r->stack_ptr[-1] ) ; \
} while ( 0 )

#define VMOP_BYTE_BNOT( A ) do { \
    r->stack_ptr[-1] = ( int8_t ) ~( r->stack_ptr[-1] ) ;    \
} while ( 0 )

#define VMOP_BYTE_BNOT_UNSIGNED( A ) do { \
    r->stack_ptr[-1] = ( uint8_t ) ~( r->stack_ptr[-1] ) ;   \
} while ( 0 )

#define VMOP_WORD_BNOT( A ) do { \
    r->stack_ptr[-1] = ( int16_t ) ~( r->stack_ptr[-1] ) ;   \
} while ( 0 )

#define VMOP_WORD_BNOT_UNSIGNED( A ) do { \
    r->stack_ptr[-1] = ( uint16_t ) ~( r->stack_ptr[-1] ) ;  \
} while ( 0 )


/* Logical operations */
#define VMOP_AND( A ) do { \
    r->stack_ptr[-2] = r->stack_ptr[-2] && r->stack_ptr[-1] ; \
    r->stack_ptr-- ;                                          \
} while ( 0 )

#define VMOP_OR( A ) do { \
    r->stack_ptr[-2] = r->stack_ptr[-2] || r->stack_ptr[-1] ; \
    r->stack_ptr-- ;                                          \
} while ( 0 )

#define VMOP_XOR( A ) do { \
    r->stack_ptr[-2] = ( r->stack_ptr[-2] != 0 ) ^( r->stack_ptr[-1] != 0 ) ;\
    r->stack_ptr-- ;                                                         \
} while ( 0 )


/* Comparisons */
#define VMOP_EQ( A ) do { \
    r->stack_ptr[-2] = ( r->stack_ptr[-2] == r->stack_ptr[-1] ) ; \
    r->stack_ptr-- ;                                              \
} while ( 0 )

#define VMOP_NE( A ) do { \
    r->stack_ptr[-2] = ( r->stack_ptr[-2] != r->stack_ptr[-1] ) ; \
    r->stack_ptr-- ;                                              \
} while ( 0 )

#define VMOP_GTE( A ) do { \
    r->stack_ptr[-2] = ( r->stack_ptr[-2] >= r->stack_ptr[-1] ) ; \
    r->stack_ptr-- ;                                              \
} while ( 0 )

#define VMOP_GTE_UNSIGNED( A ) do { \
    r->stack_ptr[-2] = (( uint32_t )r->stack_ptr[-2] >= ( uint32_t )r->stack_ptr[-1] ) ;\
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_LTE( A ) do { \
    r->stack_ptr[-2] = ( r->stack_ptr[-2] <= r->stack_ptr[-1] ) ; \
    r->stack_ptr-- ;                                              \
} while ( 0 )

#define VMOP_LTE_UNSIGNED( A ) do { \
    r->stack_ptr[-2] = (( uint32_t )r->stack_ptr[-2] <= ( uint32_t )r->stack_ptr[-1] ) ;\
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_LT( A ) do { \
    r->stack_ptr[-2] = ( r->stack_ptr[-2] < r->stack_ptr[-1] ) ; \
    r->stack_ptr-- ;                                             \
} while ( 0 )

#define VMOP_LT_UNSIGNED( A ) do { \
    r->stack_ptr[-2] = (( uint32_t )r->stack_ptr[-2] < ( uint32_t )r->stack_ptr[-1] ) ;\
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_GT( A ) do { \
    r->stack_ptr[-2] = ( r->stack_ptr[-2] > r->stack_ptr[-1] ) ; \
    r->stack_ptr-- ;                                             \
} while ( 0 )

#define VMOP_GT_UNSIGNED( A ) do { \
    r->stack_ptr[-2] = (( uint32_t )r->stack_ptr[-2] > ( uint32_t )r->stack_ptr[-1] ) ;\
    r->stack_ptr-- ;                                                         \
} while ( 0 )


/* Floating point comparisons */
#define VMOP_EQ_FLOAT( A ) do { \
    r->stack_ptr[-2] = ( stack_get_f( r->stack_ptr[-2] ) == stack_get_f( r->stack_ptr[-1] ) ) ;\
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_NE_FLOAT( A ) do { \
    r->stack_ptr[-2] = ( stack_get_f( r->stack_ptr[-2] ) != stack_get_f( r->stack_ptr[-1] ) ) ;\
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_GTE_FLOAT( A ) do { \
    r->stack_ptr[-2] = ( stack_get_f( r->stack_ptr[-2] ) >= stack_get_f( r->stack_ptr[-1] ) ) ;\
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_LTE_FLOAT( A ) do { \
    r->stack_ptr[-2] = ( stack_get_f( r->stack_ptr[-2] ) <= stack_get_f( r->stack_ptr[-1] ) ) ;\
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_LT_FLOAT( A ) do { \
    r->stack_ptr[-2] = ( stack_get_f( r->stack_ptr[-2] ) < stack_get_f( r->stack_ptr[-1] ) ) ;\
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_GT_FLOAT( A ) do { \
    r->stack_ptr[-2] = ( stack_get_f( r->stack_ptr[-2] ) > stack_get_f( r->stack_ptr[-1] ) ) ;\
    r->stack_ptr-- ;                                                         \
} while ( 0 )


/* String comparisons */
#define VMOP_EQ_STRING( A ) do { \
    n = string_comp( r->stack_ptr[-2], r->stack_ptr[-1] ) == 0 ; \
    string_discard( r->stack_ptr[-2] );                          \
    string_discard( r->stack_ptr[-1] );                          \
    r->stack_ptr[-2] = n;                                        \
    r->stack_ptr-- ;                                             \
} while ( 0 )

#define VMOP_NE_STRING( A ) do { \
    n = string_comp( r->stack_ptr[-2], r->stack_ptr[-1] ) != 0 ; \
    string_discard( r->stack_ptr[-2] );                          \
    string_discard( r->stack_ptr[-1] );                          \
    r->stack_ptr[-2] = n;                                        \
    r->stack_ptr-- ;                                             \
} while ( 0 )

#define VMOP_GTE_STRING( A ) do { \
    n = string_comp( r->stack_ptr[-2], r->stack_ptr[-1] ) >= 0 ; \
    string_discard( r->stack_ptr[-2] );                          \
    string_discard( r->stack_ptr[-1] );                          \
    r->stack_ptr[-2] = n;                                        \
    r->stack_ptr-- ;                                             \
} while ( 0 )

#define VMOP_LTE_STRING( A ) do { \
    n = string_comp( r->stack_ptr[-2], r->stack_ptr[-1] ) <= 0 ; \
    string_discard( r->stack_ptr[-2] );                          \
    string_discard( r->stack_ptr[-1] );                          \
    r->stack_ptr[-2] = n;                                        \
    r->stack_ptr-- ;                                             \
} while ( 0 )

#define VMOP_LT_STRING( A ) do { \
    n = string_comp( r->stack_ptr[-2], r->stack_ptr[-1] ) <  0 ; \
    string_discard( r->stack_ptr[-2] );                          \
    string_discard( r->stack_ptr[-1] );                          \
    r->stack_ptr[-2] = n;                                        \
    r->stack_ptr-- ;                                             \
} while ( 0 )

#define VMOP_GT_STRING( A ) do { \
    n = string_comp( r->stack_ptr[-2], r->stack_ptr[-1] ) >  0 ; \
    string_discard( r->stack_ptr[-2] );                          \
    string_discard( r->stack_ptr[-1] );                          \
    r->stack_ptr[-2] = n;                                        \
    r->stack_ptr-- ;                                             \
} while ( 0 )


/* String operations */
#define VMOP_VARADD_STRING( A ) do { \
    n = *( int32_t * )bgd_vm_ptr( r->stack_ptr[-2] ) ;                       \
    *( int32_t * )bgd_vm_ptr( r->stack_ptr[-2] ) = string_add( n, r->stack_ptr[-1] ) ;\
    string_use( *( int32_t * )bgd_vm_ptr( r->stack_ptr[-2] ) );              \
    string_discard( n );                                                     \
    string_discard( r->stack_ptr[-1] );                                      \
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_LETNP_STRING( A ) do { \
    string_discard( *( int32_t * )bgd_vm_ptr( r->stack_ptr[-2] ) );      \
    ( *( int32_t * )bgd_vm_ptr( r->stack_ptr[-2] ) ) = r->stack_ptr[-1]; \
    r->stack_ptr -= 2 ;                                                  \
} while ( 0 )

#define VMOP_LET_STRING( A ) do { \
    string_discard( *( int32_t * )bgd_vm_ptr( r->stack_ptr[-2] ) );      \
    ( *( int32_t * )bgd_vm_ptr( r->stack_ptr[-2] ) ) = r->stack_ptr[-1]; \
    r->stack_ptr-- ;                                                     \
} while ( 0 )

#define VMOP_ADD_STRING( A ) do { \
    n = string_add( r->stack_ptr[-2], r->stack_ptr[-1] );    \
    string_use( n ) ;                                        \
    string_discard( r->stack_ptr[-2] );                      \
    string_discard( r->stack_ptr[-1] );                      \
    r->stack_ptr-- ;                                         \
    r->stack_ptr[-1] = n ;                                   \
} while ( 0 )

#define VMOP_INT2STR( A ) do { \
    r->stack_ptr[-( A ) - 1] = string_itoa( r->stack_ptr[-( A ) - 1] ) ; \
    string_use( r->stack_ptr[-( A ) - 1] ) ;                             \
} while ( 0 )

#define VMOP_INT2STR_UNSIGNED( A ) do { \
    r->stack_ptr[-( A ) - 1] = string_uitoa( r->stack_ptr[-( A ) - 1] ) ; \
    string_use( r->stack_ptr[-( A ) - 1] ) ;                              \
} while ( 0 )

#define VMOP_INT2STR_WORD( A ) do { \
    r->stack_ptr[-( A ) - 1] = string_itoa( r->stack_ptr[-( A ) - 1] ) ; \
    string_use( r->stack_ptr[-( A ) - 1] ) ;                             \
} while ( 0 )

#define VMOP_INT2STR_UNSIGNED_WORD( A ) do { \
    r->stack_ptr[-( A ) - 1] = string_uitoa( r->stack_ptr[-( A ) - 1] ) ; \
    string_use( r->stack_ptr[-( A ) - 1] ) ;                              \
} while ( 0 )

#define VMOP_INT2STR_BYTE( A ) do { \
    r->stack_ptr[-( A ) - 1] = string_itoa( r->stack_ptr[-( A ) - 1] ) ; \
    string_use( r->stack_ptr[-( A ) - 1] ) ;                             \
} while ( 0 )

#define VMOP_INT2STR_UNSIGNED_BYTE( A ) do { \
    r->stack_ptr[-( A ) - 1] = string_uitoa( r->stack_ptr[-( A ) - 1] ) ; \
    string_use( r->stack_ptr[-( A ) - 1] ) ;                              \
} while ( 0 )

#define VMOP_FLOAT2STR( A ) do { \
    r->stack_ptr[-( A ) - 1] = string_ftoa( stack_get_f( r->stack_ptr[-( A ) - 1] ) ) ;\
    string_use( r->stack_ptr[-( A ) - 1] ) ;                                 \
} while ( 0 )

#define VMOP_CHR2STR( A ) do { \
    buffer[0] = ( uint8_t )r->stack_ptr[-( A ) - 1] ;        \
    buffer[1] = 0 ;                                          \
    r->stack_ptr[-( A ) - 1] = string_new( buffer ) ;        \
    string_use( r->stack_ptr[-( A ) - 1] ) ;                 \
} while ( 0 )

#define VMOP_STRI2CHR( A ) do { \
    n = string_char( r->stack_ptr[-2], r->stack_ptr[-1] ) ;  \
    string_discard( r->stack_ptr[-2] );                      \
    r->stack_ptr-- ;                                         \
    r->stack_ptr[-1] = n ;                                   \
} while ( 0 )

#define VMOP_STR2CHR( A ) do { \
    n = r->stack_ptr[-( A ) - 1] ;                           \
    r->stack_ptr[-1] = *string_get( n ) ;                    \
    string_discard( n );                                     \
} while ( 0 )

#define VMOP_POINTER2STR( A ) do { \
    r->stack_ptr[-( A ) - 1] = string_ptoa( *( void ** ) & r->stack_ptr[-( A ) - 1] ) ;\
    string_use( r->stack_ptr[-( A ) - 1] ) ;                                 \
} while ( 0 )

#define VMOP_STR2FLOAT( A ) do { \
    n = r->stack_ptr[-( A ) - 1] ;                                           \
    str = ( char * )string_get( n ) ;                                        \
    r->stack_ptr[-( A ) - 1] = stack_from_f( str ? ( float )atof( str ) : 0.0f ) ;\
    string_discard( n ) ;                                                    \
} while ( 0 )

#define VMOP_STR2INT( A ) do { \
    n = r->stack_ptr[-( A ) - 1] ;                           \
    str = ( char * )string_get( n ) ;                        \
    r->stack_ptr[-( A ) - 1] = str ? atoi( str ) : 0 ;       \
    string_discard( n ) ;                                    \
} while ( 0 )


/* Fixed-length strings operations*/
#define VMOP_A2STR( A ) do { \
    str = ( char * )bgd_vm_ptr( r->stack_ptr[-( A ) - 1] ) ; \
    n = string_new( str );                                   \
    string_use( n );                                         \
    r->stack_ptr[-( A ) - 1] = n ;                           \
} while ( 0 )

#define VMOP_STR2A( A ) do { \
    n = r->stack_ptr[-1];                                                    \
    strncpy( ( char * )bgd_vm_ptr( r->stack_ptr[-2] ), string_get( n ), ( A ) ) ;\
    (( char * )bgd_vm_ptr( r->stack_ptr[-2] ) )[( A )] = 0;                  \
    r->stack_ptr[-2] = r->stack_ptr[-1];                                     \
    r->stack_ptr--;                                                          \
} while ( 0 )

#define VMOP_STRACAT( A ) do { \
    n = r->stack_ptr[-1];                                                    \
    strncat( ( char * )bgd_vm_ptr( r->stack_ptr[-2] ), string_get( n ), (( A )-1) - strlen( ( char * )bgd_vm_ptr( r->stack_ptr[-2] ) ) ) ;\
    (( char * )bgd_vm_ptr( r->stack_ptr[-2] ) )[( A )-1] = 0;                \
    r->stack_ptr[-2] = r->stack_ptr[-1];                                     \
    r->stack_ptr--;                                                          \
} while ( 0 )


/* Direct operations with variables DWORD type */
#define VMOP_LETNP( A ) do { \
    ( *( int32_t * )bgd_vm_ptr( r->stack_ptr[-2] ) ) = r->stack_ptr[-1] ; \
    BGD_TRACE(visual_store(r, (uintptr_t)bgd_vm_ptr(r->stack_ptr[-2])));  \
    r->stack_ptr -= 2 ;                                                   \
} while ( 0 )

#define VMOP_LET( A ) do { \
    ( *( int32_t * )bgd_vm_ptr( r->stack_ptr[-2] ) ) = r->stack_ptr[-1] ; \
    BGD_TRACE(visual_store(r, (uintptr_t)bgd_vm_ptr(r->stack_ptr[-2])));  \
    r->stack_ptr-- ;                                                      \
} while ( 0 )

#define VMOP_INC( A ) do { \
    ( *( int32_t * )bgd_vm_ptr( r->stack_ptr[-1] ) ) += ( A ) ;          \
    BGD_TRACE(visual_store(r, (uintptr_t)bgd_vm_ptr(r->stack_ptr[-1]))); \
} while ( 0 )

#define VMOP_DEC( A ) do { \
    ( *( int32_t * )bgd_vm_ptr( r->stack_ptr[-1] ) ) -= ( A ) ;          \
    BGD_TRACE(visual_store(r, (uintptr_t)bgd_vm_ptr(r->stack_ptr[-1]))); \
} while ( 0 )

#define VMOP_POSTDEC( A ) do { \
    ( *( int32_t * )bgd_vm_ptr( r->stack_ptr[-1] ) ) -= ( A ) ;              \
    BGD_TRACE(visual_store(r, (uintptr_t)bgd_vm_ptr(r->stack_ptr[-1])));     \
    r->stack_ptr[-1] = *( int32_t * )bgd_vm_ptr( r->stack_ptr[-1] ) + ( A ) ;\
} while ( 0 )

#define VMOP_POSTINC( A ) do { \
    *(( int32_t * )bgd_vm_ptr( r->stack_ptr[-1] ) ) += ( A ) ;               \
    BGD_TRACE(visual_store(r, (uintptr_t)bgd_vm_ptr(r->stack_ptr[-1])));     \
    r->stack_ptr[-1] = *( int32_t * )bgd_vm_ptr( r->stack_ptr[-1] ) - ( A ) ;\
} while ( 0 )

#define VMOP_VARADD( A ) do { \
    *( int32_t * )bgd_vm_ptr( r->stack_ptr[-2] ) += r->stack_ptr[-1] ;   \
    BGD_TRACE(visual_store(r, (uintptr_t)bgd_vm_ptr(r->stack_ptr[-2]))); \
    r->stack_ptr-- ;                                                     \
} while ( 0 )

#define VMOP_VARSUB( A ) do { \
    *( int32_t * )bgd_vm_ptr( r->stack_ptr[-2] ) -= r->stack_ptr[-1] ;   \
    BGD_TRACE(visual_store(r, (uintptr_t)bgd_vm_ptr(r->stack_ptr[-2]))); \
    r->stack_ptr-- ;                                                     \
} while ( 0 )

#define VMOP_VARMUL( A ) do { \
    *( int32_t * )bgd_vm_ptr( r->stack_ptr[-2] ) *= r->stack_ptr[-1] ;   \
    BGD_TRACE(visual_store(r, (uintptr_t)bgd_vm_ptr(r->stack_ptr[-2]))); \
    r->stack_ptr-- ;                                                     \
} while ( 0 )

#define VMOP_VARDIV( A ) do { \
    if ( r->stack_ptr[-1] == 0 )                                             \
    {                                                                        \
        fprintf( stderr, "ERROR: Runtime error in %s(%d) - Division by zero\n", r->proc->name, LOCDWORD( r, PROCESS_ID ) ) ;\
        BGD_TRACE(editor_fault(r, "Division by zero"));                      \
        exit( 0 );                                                           \
    }                                                                        \
    *( int32_t * )bgd_vm_ptr( r->stack_ptr[-2] ) /= r->stack_ptr[-1] ;       \
    BGD_TRACE(visual_store(r, (uintptr_t)bgd_vm_ptr(r->stack_ptr[-2])));     \
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_VARMOD( A ) do { \
    if ( r->stack_ptr[-1] == 0 )                                             \
    {                                                                        \
        fprintf( stderr, "ERROR: Runtime error in %s(%d) - Division by zero\n", r->proc->name, LOCDWORD( r, PROCESS_ID ) ) ;\
        BGD_TRACE(editor_fault(r, "Division by zero"));                      \
        exit( 0 );                                                           \
    }                                                                        \
    *( int32_t * )bgd_vm_ptr( r->stack_ptr[-2] ) %= r->stack_ptr[-1] ;       \
    BGD_TRACE(visual_store(r, (uintptr_t)bgd_vm_ptr(r->stack_ptr[-2])));     \
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_VAROR( A ) do { \
    *( int32_t * )bgd_vm_ptr( r->stack_ptr[-2] ) |= r->stack_ptr[-1] ;   \
    BGD_TRACE(visual_store(r, (uintptr_t)bgd_vm_ptr(r->stack_ptr[-2]))); \
    r->stack_ptr-- ;                                                     \
} while ( 0 )

#define VMOP_VARXOR( A ) do { \
    *( int32_t * )bgd_vm_ptr( r->stack_ptr[-2] ) ^= r->stack_ptr[-1] ;   \
    BGD_TRACE(visual_store(r, (uintptr_t)bgd_vm_ptr(r->stack_ptr[-2]))); \
    r->stack_ptr-- ;                                                     \
} while ( 0 )

#define VMOP_VARAND( A ) do { \
    *( int32_t * )bgd_vm_ptr( r->stack_ptr[-2] ) &= r->stack_ptr[-1] ;   \
    BGD_TRACE(visual_store(r, (uintptr_t)bgd_vm_ptr(r->stack_ptr[-2]))); \
    r->stack_ptr-- ;                                                     \
} while ( 0 )

#define VMOP_VARROR( A ) do { \
    *( int32_t * )bgd_vm_ptr( r->stack_ptr[-2] ) >>= r->stack_ptr[-1] ;  \
    BGD_TRACE(visual_store(r, (uintptr_t)bgd_vm_ptr(r->stack_ptr[-2]))); \
    r->stack_ptr-- ;                                                     \
} while ( 0 )

#define VMOP_VARROR_UNSIGNED( A ) do { \
    *( uint32_t * )bgd_vm_ptr( r->stack_ptr[-2] ) >>= r->stack_ptr[-1] ; \
    BGD_TRACE(visual_store(r, (uintptr_t)bgd_vm_ptr(r->stack_ptr[-2]))); \
    r->stack_ptr-- ;                                                     \
} while ( 0 )

#define VMOP_VARROL( A ) do { \
    *( int32_t * )bgd_vm_ptr( r->stack_ptr[-2] ) <<= r->stack_ptr[-1] ;  \
    BGD_TRACE(visual_store(r, (uintptr_t)bgd_vm_ptr(r->stack_ptr[-2]))); \
    r->stack_ptr-- ;                                                     \
} while ( 0 )

#define VMOP_VARROL_UNSIGNED( A ) do { \
    *( uint32_t * )bgd_vm_ptr( r->stack_ptr[-2] ) <<= r->stack_ptr[-1] ; \
    BGD_TRACE(visual_store(r, (uintptr_t)bgd_vm_ptr(r->stack_ptr[-2]))); \
    r->stack_ptr-- ;                                                     \
} while ( 0 )


/* Direct operations with variables WORD type */
#define VMOP_WORD_LETNP( A ) do { \
    ( *( int16_t * )bgd_vm_ptr( r->stack_ptr[-2] ) ) = r->stack_ptr[-1] ; \
    r->stack_ptr -= 2 ;                                                   \
} while ( 0 )

#define VMOP_WORD_LET( A ) do { \
    ( *( int16_t * )bgd_vm_ptr( r->stack_ptr[-2] ) ) = r->stack_ptr[-1] ; \
    r->stack_ptr-- ;                                                      \
} while ( 0 )

#define VMOP_WORD_INC( A ) do { \
    ( *( int16_t * )bgd_vm_ptr( r->stack_ptr[-1] ) ) += ( A ) ; \
} while ( 0 )

#define VMOP_WORD_DEC( A ) do { \
    ( *( int16_t * )bgd_vm_ptr( r->stack_ptr[-1] ) ) -= ( A ) ; \
} while ( 0 )

#define VMOP_WORD_POSTDEC( A ) do { \
    ( *( int16_t * )bgd_vm_ptr( r->stack_ptr[-1] ) ) -= ( A ) ;              \
    r->stack_ptr[-1] = *( int16_t * )bgd_vm_ptr( r->stack_ptr[-1] ) + ( A ) ;\
} while ( 0 )

#define VMOP_WORD_POSTINC( A ) do { \
    *(( int16_t * )bgd_vm_ptr( r->stack_ptr[-1] ) ) += ( A ) ;               \
    r->stack_ptr[-1] = *( int16_t * )bgd_vm_ptr( r->stack_ptr[-1] ) - ( A ) ;\
} while ( 0 )

#define VMOP_WORD_VARADD( A ) do { \
    *( int16_t * )bgd_vm_ptr( r->stack_ptr[-2] ) += r->stack_ptr[-1] ; \
    r->stack_ptr-- ;                                                   \
} while ( 0 )

#define VMOP_WORD_VARSUB( A ) do { \
    *( int16_t * )bgd_vm_ptr( r->stack_ptr[-2] ) -= r->stack_ptr[-1] ; \
    r->stack_ptr-- ;                                                   \
} while ( 0 )

#define VMOP_WORD_VARMUL( A ) do { \
    *( int16_t * )bgd_vm_ptr( r->stack_ptr[-2] ) *= r->stack_ptr[-1] ; \
    r->stack_ptr-- ;                                                   \
} while ( 0 )

#define VMOP_WORD_VARDIV( A ) do { \
    if (( int16_t )r->stack_ptr[-1] == 0 )                                   \
    {                                                                        \
        fprintf( stderr, "ERROR: Runtime error in %s(%d) - Division by zero\n", r->proc->name, LOCDWORD( r, PROCESS_ID ) ) ;\
        BGD_TRACE(editor_fault(r, "Division by zero"));                      \
        exit( 0 );                                                           \
    }                                                                        \
    *( int16_t * )bgd_vm_ptr( r->stack_ptr[-2] ) /= ( int16_t )r->stack_ptr[-1] ;\
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_WORD_VARMOD( A ) do { \
    if (( int16_t )r->stack_ptr[-1] == 0 )                                   \
    {                                                                        \
        fprintf( stderr, "ERROR: Runtime error in %s(%d) - Division by zero\n", r->proc->name, LOCDWORD( r, PROCESS_ID ) ) ;\
        BGD_TRACE(editor_fault(r, "Division by zero"));                      \
        exit( 0 );                                                           \
    }                                                                        \
    *( int16_t * )bgd_vm_ptr( r->stack_ptr[-2] ) %= ( int16_t )r->stack_ptr[-1] ;\
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_WORD_VAROR( A ) do { \
    *( int16_t * )bgd_vm_ptr( r->stack_ptr[-2] ) |= r->stack_ptr[-1] ; \
    r->stack_ptr-- ;                                                   \
} while ( 0 )

#define VMOP_WORD_VARXOR( A ) do { \
    *( int16_t * )bgd_vm_ptr( r->stack_ptr[-2] ) ^= r->stack_ptr[-1] ; \
    r->stack_ptr-- ;                                                   \
} while ( 0 )

#define VMOP_WORD_VARAND( A ) do { \
    *( int16_t * )bgd_vm_ptr( r->stack_ptr[-2] ) &= r->stack_ptr[-1] ; \
    r->stack_ptr-- ;                                                   \
} while ( 0 )

#define VMOP_WORD_VARROR( A ) do { \
    *( int16_t * )bgd_vm_ptr( r->stack_ptr[-2] ) >>= r->stack_ptr[-1] ; \
    r->stack_ptr-- ;                                                    \
} while ( 0 )

#define VMOP_WORD_VARROR_UNSIGNED( A ) do { \
    *( uint16_t * )bgd_vm_ptr( r->stack_ptr[-2] ) >>= r->stack_ptr[-1] ; \
    r->stack_ptr-- ;                                                     \
} while ( 0 )

#define VMOP_WORD_VARROL( A ) do { \
    *( int16_t * )bgd_vm_ptr( r->stack_ptr[-2] ) <<= r->stack_ptr[-1] ; \
    r->stack_ptr-- ;                                                    \
} while ( 0 )

#define VMOP_WORD_VARROL_UNSIGNED( A ) do { \
    *( uint16_t * )bgd_vm_ptr( r->stack_ptr[-2] ) <<= r->stack_ptr[-1] ; \
    r->stack_ptr-- ;                                                     \
} while ( 0 )


/* Direct operations with variables BYTE type */
#define VMOP_BYTE_LETNP( A ) do { \
    ( *( uint8_t * )bgd_vm_ptr( r->stack_ptr[-2] ) ) = r->stack_ptr[-1] ; \
    r->stack_ptr -= 2 ;                                                   \
} while ( 0 )

#define VMOP_BYTE_LET( A ) do { \
    ( *( uint8_t * )bgd_vm_ptr( r->stack_ptr[-2] ) ) = r->stack_ptr[-1] ; \
    r->stack_ptr-- ;                                                      \
} while ( 0 )

#define VMOP_BYTE_INC( A ) do { \
    ( *( uint8_t * )bgd_vm_ptr( r->stack_ptr[-1] ) ) += ( A ) ; \
} while ( 0 )

#define VMOP_BYTE_DEC( A ) do { \
    ( *( uint8_t * )bgd_vm_ptr( r->stack_ptr[-1] ) ) -= ( A ) ; \
} while ( 0 )

#define VMOP_BYTE_POSTDEC( A ) do { \
    ( *( uint8_t * )bgd_vm_ptr( r->stack_ptr[-1] ) ) -= ( A ) ;              \
    r->stack_ptr[-1] = *( uint8_t * )bgd_vm_ptr( r->stack_ptr[-1] ) + ( A ) ;\
} while ( 0 )

#define VMOP_BYTE_POSTINC( A ) do { \
    *(( uint8_t * )bgd_vm_ptr( r->stack_ptr[-1] ) ) += ( A ) ;               \
    r->stack_ptr[-1] = *( uint8_t * )bgd_vm_ptr( r->stack_ptr[-1] ) - ( A ) ;\
} while ( 0 )

#define VMOP_BYTE_VARADD( A ) do { \
    *( uint8_t * )bgd_vm_ptr( r->stack_ptr[-2] ) += r->stack_ptr[-1] ; \
    r->stack_ptr-- ;                                                   \
} while ( 0 )

#define VMOP_BYTE_VARSUB( A ) do { \
    *( uint8_t * )bgd_vm_ptr( r->stack_ptr[-2] ) -= r->stack_ptr[-1] ; \
    r->stack_ptr-- ;                                                   \
} while ( 0 )

#define VMOP_BYTE_VARMUL( A ) do { \
    *( uint8_t * )bgd_vm_ptr( r->stack_ptr[-2] ) *= r->stack_ptr[-1] ; \
    r->stack_ptr-- ;                                                   \
} while ( 0 )

#define VMOP_BYTE_VARDIV( A ) do { \
    if (( uint8_t )r->stack_ptr[-1] == 0 )                                   \
    {                                                                        \
        fprintf( stderr, "ERROR: Runtime error in %s(%d) - Division by zero\n", r->proc->name, LOCDWORD( r, PROCESS_ID ) ) ;\
        BGD_TRACE(editor_fault(r, "Division by zero"));                      \
        exit( 0 );                                                           \
    }                                                                        \
    *( uint8_t * )bgd_vm_ptr( r->stack_ptr[-2] ) /= ( uint8_t )r->stack_ptr[-1] ;\
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_BYTE_VARMOD( A ) do { \
    if (( uint8_t )r->stack_ptr[-1] == 0 )                                   \
    {                                                                        \
        fprintf( stderr, "ERROR: Runtime error in %s(%d) - Division by zero\n", r->proc->name, LOCDWORD( r, PROCESS_ID ) ) ;\
        BGD_TRACE(editor_fault(r, "Division by zero"));                      \
        exit( 0 );                                                           \
    }                                                                        \
    *( uint8_t * )bgd_vm_ptr( r->stack_ptr[-2] ) %= ( uint8_t )r->stack_ptr[-1] ;\
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_BYTE_VAROR( A ) do { \
    *( uint8_t * )bgd_vm_ptr( r->stack_ptr[-2] ) |= r->stack_ptr[-1] ; \
    r->stack_ptr-- ;                                                   \
} while ( 0 )

#define VMOP_BYTE_VARXOR( A ) do { \
    *( uint8_t * )bgd_vm_ptr( r->stack_ptr[-2] ) ^= r->stack_ptr[-1] ; \
    r->stack_ptr-- ;                                                   \
} while ( 0 )

#define VMOP_BYTE_VARAND( A ) do { \
    *( uint8_t * )bgd_vm_ptr( r->stack_ptr[-2] ) &= r->stack_ptr[-1] ; \
    r->stack_ptr-- ;                                                   \
} while ( 0 )

#define VMOP_BYTE_VARROR( A ) do { \
    *( int8_t * )bgd_vm_ptr( r->stack_ptr[-2] ) >>= r->stack_ptr[-1] ; \
    r->stack_ptr-- ;                                                   \
} while ( 0 )

#define VMOP_BYTE_VARROR_UNSIGNED( A ) do { \
    *( uint8_t * )bgd_vm_ptr( r->stack_ptr[-2] ) >>= r->stack_ptr[-1] ; \
    r->stack_ptr-- ;                                                    \
} while ( 0 )

#define VMOP_BYTE_VARROL( A ) do { \
    *( int8_t * )bgd_vm_ptr( r->stack_ptr[-2] ) <<= r->stack_ptr[-1] ; \
    r->stack_ptr-- ;                                                   \
} while ( 0 )

#define VMOP_BYTE_VARROL_UNSIGNED( A ) do { \
    *( uint8_t * )bgd_vm_ptr( r->stack_ptr[-2] ) <<= r->stack_ptr[-1] ; \
    r->stack_ptr-- ;                                                    \
} while ( 0 )


/* Direct operations with variables FLOAT type.
 * Destination is a 32-bit cell. The stack value must go through
 * stack_get_f: punning *(float *)&intptr_t reads the high 32 bits
 * on LP64 big-endian (PS3), so y += 0.25 became y += 0. */
#define VMOP_FLOAT_LETNP( A ) do { \
    ( *( float * )bgd_vm_ptr( r->stack_ptr[-2] ) ) = stack_get_f( r->stack_ptr[-1] ) ;\
    r->stack_ptr -= 2 ;                                                      \
} while ( 0 )

#define VMOP_FLOAT_LET( A ) do { \
    ( *( float * )bgd_vm_ptr( r->stack_ptr[-2] ) ) = stack_get_f( r->stack_ptr[-1] ) ;\
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_FLOAT_INC( A ) do { \
    ( *( float * )bgd_vm_ptr( r->stack_ptr[-1] ) ) += ( A ) ; \
} while ( 0 )

#define VMOP_FLOAT_DEC( A ) do { \
    ( *( float * )bgd_vm_ptr( r->stack_ptr[-1] ) ) -= ( A ) ; \
} while ( 0 )

#define VMOP_FLOAT_POSTDEC( A ) do { \
    ( *( float * )bgd_vm_ptr( r->stack_ptr[-1] ) ) -= ( A ) ;                \
    r->stack_ptr[-1] = *( uint32_t * )bgd_vm_ptr( r->stack_ptr[-1] ) + ( A ) ;\
} while ( 0 )

#define VMOP_FLOAT_POSTINC( A ) do { \
    *(( float * )bgd_vm_ptr( r->stack_ptr[-1] ) ) += ( A ) ;                 \
    r->stack_ptr[-1] = *( uint32_t * )bgd_vm_ptr( r->stack_ptr[-1] ) - ( A ) ;\
} while ( 0 )

#define VMOP_FLOAT_VARADD( A ) do { \
    *( float * )bgd_vm_ptr( r->stack_ptr[-2] ) += stack_get_f( r->stack_ptr[-1] ) ;\
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_FLOAT_VARSUB( A ) do { \
    *( float * )bgd_vm_ptr( r->stack_ptr[-2] ) -= stack_get_f( r->stack_ptr[-1] ) ;\
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_FLOAT_VARMUL( A ) do { \
    *( float * )bgd_vm_ptr( r->stack_ptr[-2] ) *= stack_get_f( r->stack_ptr[-1] ) ;\
    r->stack_ptr-- ;                                                         \
} while ( 0 )

#define VMOP_FLOAT_VARDIV( A ) do { \
    *( float * )bgd_vm_ptr( r->stack_ptr[-2] ) /= stack_get_f( r->stack_ptr[-1] ) ;\
    r->stack_ptr-- ;                                                         \
} while ( 0 )


/* Switch */
#define VMOP_SWITCH( A ) do { \
    r->switchval = *--r->stack_ptr ;                         \
    r->cased = 0 ;                                           \
} while ( 0 )

#define VMOP_SWITCH_STRING( A ) do { \
    if ( r->switchval_string != 0 ) string_discard( r->switchval_string ); \
    r->switchval_string = *--r->stack_ptr;                                 \
    r->cased = 0;                                                          \
} while ( 0 )

#define VMOP_CASE( A ) do { \
    if ( r->switchval == *--r->stack_ptr ) r->cased = 2 ;    \
} while ( 0 )

#define VMOP_CASE_STRING( A ) do { \
    if ( string_comp( r->switchval_string, *--r->stack_ptr ) == 0 ) r->cased = 2 ;\
    string_discard( *r->stack_ptr );                                         \
    string_discard( r->stack_ptr[-1] );                                      \
} while ( 0 )

#define VMOP_CASE_R( A ) do { \
    r->stack_ptr -= 2 ;                                                      \
    if ( r->switchval >= r->stack_ptr[0] && r->switchval <= r->stack_ptr[1] ) r->cased = 1 ;\
} while ( 0 )

#define VMOP_CASE_R_STRING( A ) do { \
    r->stack_ptr -= 2;                                               \
    if ( string_comp( r->switchval_string, r->stack_ptr[0] ) >= 0 && \
         string_comp( r->switchval_string, r->stack_ptr[1] ) <= 0 )  \
        r->cased = 1;                                                \
    string_discard( r->stack_ptr[0] );                               \
    string_discard( r->stack_ptr[1] );                               \
} while ( 0 )


/* Handlers */
#define VMOP_EXITHNDLR( A ) do { \
    r->exitcode = ( A ) ;                                    \
} while ( 0 )

#define VMOP_ERRHNDLR( A ) do { \
    r->errorcode = ( A ) ;                                   \
} while ( 0 )


/* Others */
#define VMOP_DEBUG( A ) do { \
    if ( dcb.data.NSourceFiles )                                             \
    {                                                                        \
        if ( debug > 0 ) printf( "\n::: DEBUG from %s(%d)\n", r->proc->name, LOCDWORD( r, PROCESS_ID ) ) ;\
        debug_next = 1;                                                      \
    }                                                                        \
} while ( 0 )

#include "vm_optable.h"

#endif
