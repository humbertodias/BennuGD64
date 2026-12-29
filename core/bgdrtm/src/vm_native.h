/*
 * Support for the C that `bgdc --native` writes (doc/native.md).
 *
 * Each process becomes one function that runs its bytecode instruction by
 * instruction, with the instruction pointer replaced by C labels: L<offset>
 * is the instruction at that word offset of the process code. Straight-line
 * instructions are the VMOP_* macros of vm_ops.h, the same ones that the
 * interpreter expands. The rest are the VMN_* macros below, each a copy of its
 * case in interpreter.c with "ptr" fixed at compile time.
 *
 * The bytecode stays loaded: instances keep r->code and r->codeptr as offsets
 * into it, so FRAME, CALL, CLONE, ONEXIT and the debugger-free runtime work as
 * with the interpreter. A function entered at an offset it has no label for
 * runs the interpreter instead.
 */

#ifndef __VM_NATIVE_H
#define __VM_NATIVE_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "bgdrtm.h"
#include "dcb.h"
#include "sysprocs_p.h"
#include "pslang.h"
#include "instance.h"
#include "offsets.h"
#include "xstrings.h"
#include "xctype.h"
#include "bgd_lowmem.h"
#include "typedef_st.h"
#include "debugger/mode.h"

/* The stack pointer lives in a C local, sp, which the C compiler can keep in
 * a register: r->stack_ptr is a field in memory, which every store through a
 * pointer might change. r->stack_ptr is brought up to date (VM_SYNC_OUT)
 * before anything outside this function can read it: a system function,
 * CALL, CLONE, the interpreter (VMN_FALLBACK) and leaving (vmn_leave); sp is
 * read back (VM_SYNC_IN) after a system function. */
#define VM_SP           sp
#define VM_SYNC_OUT     ( r->stack_ptr = sp )
#define VM_SYNC_IN      ( sp = r->stack_ptr )

#include "vm_ops.h"

/* One translated process, matched with the loaded one by index, code size and
 * a hash of the code (bgd_native_register in native.c). */
typedef struct
{
    const char * name ;
    int          index ;
    int          code_size ;    /* words */
    uint32_t     code_hash ;    /* FNV-1a over the code words */
    int       ( * func )( INSTANCE * ) ;
}
BGD_NATIVE_PROC ;

extern void     bgd_native_register( const BGD_NATIVE_PROC * table, int count ) ;
extern uint32_t bgd_native_code_hash( const int * code, int words ) ;

/* Locals of every translated function: the interpreter's, plus the code base. */
#define VMN_LOCALS                                                              \
    int * const code = r->code ;                                                \
    int * ptr = r->codeptr ;                                                    \
    intptr_t * sp = r->stack_ptr ;                                              \
    int n, status, return_value = LOCDWORD( r, PROCESS_ID ) ;                   \
    SYSPROC * p = NULL ;                                                        \
    INSTANCE * i = NULL ;                                                       \
    static char buffer[16] ;                                                    \
    char * str = NULL ;                                                         \
    int child_is_alive = 0 ;                                                    \
    ( void ) n ; ( void ) status ; ( void ) p ; ( void ) i ; ( void ) str ;     \
    ( void ) buffer ; ( void ) child_is_alive ; ( void ) sp

/* What instance_go does before the first instruction. */
#define VMN_ENTER()                                                             \
    do {                                                                        \
        if ( instance_pre_execute_hook_count )                                  \
            for ( n = 0; n < instance_pre_execute_hook_count; n++ )             \
                instance_pre_execute_hook_list[n]( r );                         \
        trace_sentence = -1;                                                    \
    } while ( 0 )

/* Not an instruction start of this process: let the interpreter run it. */
#define VMN_FALLBACK( off )                                                     \
    do { VM_SYNC_OUT ; r->codeptr = code + ( off ); return instance_go_interpret( r ); } while ( 0 )

/* The checks at the top of the interpreter loop, before instruction off. */
#define VMN_STEP( off )                                                         \
    do {                                                                        \
        if ( VM_SP < r->stack )                                          \
        {                                                                       \
            fprintf( stderr, "ERROR: Runtime error in %s(%d) - Critical Stack Problem StackBase=%p StackPTR=%p\n", r->proc->name, LOCDWORD( r, PROCESS_ID ), (void *)r->stack, (void *)VM_SP ) ; \
            exit( 0 );                                                          \
        }                                                                       \
        if ( must_exit ) { ptr = code + ( off ); goto vmn_leave; }              \
        status = LOCDWORD( r, STATUS );                                         \
        if (( status & ~STATUS_WAITING_MASK ) == STATUS_KILLED || ( status & STATUS_WAITING_MASK ) ) \
        {                                                                       \
            ptr = r->codeptr = code + ( off );                                  \
            return_value = LOCDWORD( r, PROCESS_ID );                           \
            goto vmn_leave;                                                     \
        }                                                                       \
    } while ( 0 )

/* Jumps */
#define VMN_JUMP( L )       goto L
#define VMN_JTRUE( L )      do { VM_SP-- ; if ( *VM_SP ) goto L ; } while ( 0 )
#define VMN_JFALSE( L )     do { VM_SP-- ; if ( !*VM_SP ) goto L ; } while ( 0 )
#define VMN_JTTRUE( L )     do { if ( VM_SP[-1] ) goto L ; } while ( 0 )
#define VMN_JTFALSE( L )    do { if ( !VM_SP[-1] ) goto L ; } while ( 0 )
#define VMN_JNOCASE( L )    do { if ( r->cased < 1 ) goto L ; } while ( 0 )

/* CALL label: in-process subroutine, back through END/RETURN */
#define VMN_NCALL( off, L )                                                     \
    do { *VM_SP++ = ( off ) + 2 ; r->call_level++ ; goto L ; } while ( 0 )

/* END and RETURN inside a CALL label: jump back to the pushed offset */
#define VMN_SUBRETURN()                                                         \
    do { ptr = code + *--VM_SP ; r->call_level-- ; goto vmn_dispatch ; } while ( 0 )

#define VMN_CLONE( off, L )                                                     \
    do {                                                                        \
        VM_SYNC_OUT ;                                                           \
        i = instance_duplicate( r ) ;                                           \
        if ( !i )                                                               \
        {                                                                       \
            fprintf( stderr, "ERROR: Runtime error in %s(%d) - Cannot clone process (out of memory or process IDs)\n", r->proc->name, LOCDWORD( r, PROCESS_ID ) ) ; \
            exit( 0 );                                                          \
        }                                                                       \
        i->codeptr = code + ( off ) + 2 ;                                       \
        goto L ;                                                                \
    } while ( 0 )

/* CALL (with a return value) and PROC: run the child now; if it waits in a
 * FRAME, this instance waits too and resumes at the next instruction. */
#define VMN_CALL( off, is_call, A )                                             \
    do {                                                                        \
        PROCDEF * proc = procdef_get( A ) ;                                     \
        if ( !proc )                                                            \
        {                                                                       \
            fprintf( stderr, "ERROR: Runtime error in %s(%d) - Unknown process\n", r->proc->name, LOCDWORD( r, PROCESS_ID ) ) ; \
            exit( 0 );                                                          \
        }                                                                       \
        i = instance_new( proc, r ) ;                                           \
        if ( !i )                                                               \
        {                                                                       \
            fprintf( stderr, "ERROR: Runtime error in %s(%d) - Cannot create process %s (out of memory or process IDs)\n", r->proc->name, LOCDWORD( r, PROCESS_ID ), proc->name ) ; \
            exit( 0 );                                                          \
        }                                                                       \
        for ( n = 0; n < proc->params; n++ )                                    \
            PRIDWORD( i, 4 * n ) = VM_SP[-proc->params+n] ;              \
        VM_SP -= proc->params ;                                          \
        LOCDWORD( r, STATUS ) |= STATUS_WAITING_MASK;                           \
        i->called_by = r;                                                       \
        if ( is_call )                                                          \
        {                                                                       \
            r->stack[0] |= STACK_RETURN_VALUE;                                  \
            VM_SP++;                                                     \
            VM_SYNC_OUT ;                                                       \
            *VM_SP = instance_go( i );                                   \
        }                                                                       \
        else                                                                    \
        {                                                                       \
            r->stack[0] &= ~STACK_RETURN_VALUE;                                 \
            VM_SYNC_OUT ;                                                       \
            instance_go( i );                                                   \
        }                                                                       \
        child_is_alive = instance_exists( i );                                  \
        if ( child_is_alive &&                                                  \
                (                                                               \
                    (( status = LOCDWORD( r, STATUS ) ) &  STATUS_WAITING_MASK ) || \
                    ( status & ~STATUS_WAITING_MASK ) == STATUS_FROZEN ||       \
                    ( status & ~STATUS_WAITING_MASK ) == STATUS_SLEEPING        \
                )                                                               \
           )                                                                    \
        {                                                                       \
            i->called_by = r;                                                   \
            r->codeptr = code + ( off ) + 2 ;                                   \
            if ( is_call ) r->stack[0] |= STACK_RETURN_VALUE;                   \
            else           r->stack[0] &= ~STACK_RETURN_VALUE;                  \
            return 0;                                                           \
        }                                                                       \
        LOCDWORD( r, STATUS ) &= ~STATUS_WAITING_MASK;                          \
        if ( child_is_alive ) i->called_by = NULL;                              \
    } while ( 0 )

#define VMN_TYPE( A )                                                           \
    do {                                                                        \
        PROCDEF * proct = procdef_get( A ) ;                                    \
        if ( !proct )                                                           \
        {                                                                       \
            fprintf( stderr, "ERROR: Runtime error in %s(%d) - Invalid type\n", r->proc->name, LOCDWORD( r, PROCESS_ID ) ) ; \
            exit( 0 );                                                          \
        }                                                                       \
        *VM_SP++ = proct->type ;                                         \
    } while ( 0 )

#define VMN_FRAME( off )                                                        \
    do {                                                                        \
        LOCINT32( r, FRAME_PERCENT ) += VM_SP[-1];                       \
        VM_SP-- ;                                                        \
        r->codeptr = code + ( off ) + 1 ;                                       \
        return_value = LOCDWORD( r, PROCESS_ID );                               \
        if ( !( r->proc->flags & PROC_FUNCTION ) &&                             \
                r->called_by && instance_exists( r->called_by ) && ( LOCDWORD( r->called_by, STATUS ) & STATUS_WAITING_MASK ) ) \
        {                                                                       \
            if ( r->called_by->stack && ( r->called_by->stack[0] & STACK_RETURN_VALUE ) ) \
                r->called_by->stack_ptr[-1] = return_value;                     \
            LOCDWORD( r->called_by, STATUS ) &= ~STATUS_WAITING_MASK;           \
            r->called_by = NULL;                                                \
        }                                                                       \
        ptr = code + ( off ) ;                                                  \
        goto vmn_leave ;                                                        \
    } while ( 0 )

#define VMN_END( off )                                                          \
    do {                                                                        \
        if ( r->call_level > 0 ) VMN_SUBRETURN();                               \
        if ( LOCDWORD( r, STATUS ) != STATUS_DEAD ) LOCDWORD( r, STATUS ) = STATUS_KILLED ; \
        ptr = code + ( off ) ;                                                  \
        goto vmn_leave ;                                                        \
    } while ( 0 )

#define VMN_RETURN( off )                                                       \
    do {                                                                        \
        if ( r->call_level > 0 ) VMN_SUBRETURN();                               \
        if ( LOCDWORD( r, STATUS ) != STATUS_DEAD ) LOCDWORD( r, STATUS ) = STATUS_KILLED ; \
        VM_SP-- ;                                                        \
        return_value = *VM_SP ;                                          \
        ptr = code + ( off ) ;                                                  \
        goto vmn_leave ;                                                        \
    } while ( 0 )

#define VMN_SENTENCE( A )   do { trace_sentence = ( A ); trace_instance = r; } while ( 0 )

/* A system function that bgdcore implements (bgdcore_native.h), called
 * directly. The arguments and the result go as VMOP_SYSCALL and the module's
 * glue pass them: n parameters leave the stack, VMN_ARG_F/I/S(k) is parameter
 * k read as the glue reads params[k], after runs once the call is done (the
 * glue's string_discard of its string parameters: VMN_DISCARD), and the
 * result replaces the parameters. */
#define VMN_ARG_F( k )      stack_get_f( VM_SP[( k )] )   /* the low 32 bits, as the VM reads a float */
#define VMN_ARG_I( k )      ( ( int32_t ) VM_SP[( k )] )
#define VMN_ARG_S( k )      string_get( VM_SP[( k )] )
#define VMN_DISCARD( k )    string_discard( VM_SP[( k )] )

#define VMN_BGC_F( n, call, after ) do {                                        \
    VM_SP -= ( n ) ;                                                     \
    {                                                                           \
        float vmn_res = ( call ) ;                                              \
        int32_t vmn_bits ;                                                      \
        after                                                                   \
        memcpy( &vmn_bits, &vmn_res, sizeof( vmn_bits ) ) ;                     \
        *VM_SP = ( intptr_t )( uint32_t ) vmn_bits ;                     \
    }                                                                           \
    VM_SP++ ;                                                            \
} while ( 0 )

#define VMN_BGC_S( n, call, after ) do {                                        \
    VM_SP -= ( n ) ;                                                     \
    {                                                                           \
        int vmn_res = string_adopt( ( call ) ) ;                                \
        after                                                                   \
        string_use( vmn_res ) ;                                                 \
        *VM_SP = ( intptr_t ) vmn_res ;                                  \
    }                                                                           \
    VM_SP++ ;                                                            \
} while ( 0 )

/* bgdcore functions that take the runtime's character tables (xctype.h). */
#define VMN_STR_UCASE( s )          bgc_str_map( ( s ), c_upper )
#define VMN_STR_LCASE( s )          bgc_str_map( ( s ), c_lower )
#define VMN_STR_CASECMP( a, b )     bgc_str_casecmp( ( a ), ( b ), c_upper )

#define VMN_BGC_I( n, call, after ) do {                                        \
    VM_SP -= ( n ) ;                                                     \
    {                                                                           \
        int32_t vmn_res = ( call ) ;                                            \
        after                                                                   \
        *VM_SP = ( intptr_t ) vmn_res ;                                  \
    }                                                                           \
    VM_SP++ ;                                                            \
} while ( 0 )

#endif
