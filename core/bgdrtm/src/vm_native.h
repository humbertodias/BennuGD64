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

/* The form of the C that bgdc --native writes for these macros: the C checks
 * it, so that a C written by another version (a bgdc --project kept apart
 * from its checkout) stops the build instead of building wrong. Raise it when
 * the generated C or the macros it uses change in a way the other side can't
 * take. */
#define VMN_FORMAT 1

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

/* The stack pointer is a C local, sp, in one of two modes, which the
 * generated C picks for each function by defining VMN_MODE:
 *
 * P: sp points into the instance's stack, r->stack. The C compiler can keep
 *    sp in a register, but not the values: r->stack is memory that every
 *    store through a pointer might change.
 * L: the values are in a local array, vs[], and before every instruction the
 *    generated C sets sp = vs + <depth>: bgdc works out the depth of every
 *    instruction (native_c.c). The indexes into vs[] are then constants, and
 *    the C compiler can keep the values in registers. r->stack is canonical
 *    only while the function is not running: on entry (VMN_LOAD) the values
 *    come from it, and they go back to it (VM_SYNC_OUT) before anything
 *    outside the function can read it.
 *
 * In both, before a system function, CALL, CLONE, the interpreter
 * (VMN_FALLBACK) and every goto vmn_leave:
 *   VM_SYNC_OUT   r->stack holds every value up to sp, r->stack_ptr = sp;
 * and around a system function:
 *   VM_SYNC_SP    r->stack_ptr goes down to sp (the parameters), no copy;
 *   VM_SYNC_IN    after it: sp as the call left r->stack_ptr (P only);
 * and after a CALL, whose child writes its return value to r->stack:
 *   VM_SYNC_TOP   the value on top read back (L only). */
#define VMN_CAT_( a, b )    a ## b
#define VMN_CAT( a, b )     VMN_CAT_( a, b )

#define VM_SP           sp
#define VM_SYNC_OUT     VMN_CAT( VMN_SYNC_OUT_, VMN_MODE )
#define VM_SYNC_SP      VMN_CAT( VMN_SYNC_SP_, VMN_MODE )
#define VM_SYNC_IN      VMN_CAT( VMN_SYNC_IN_, VMN_MODE )
#define VM_SYNC_TOP     VMN_CAT( VMN_SYNC_TOP_, VMN_MODE )

#define VMN_SYNC_OUT_P  ( r->stack_ptr = sp )
#define VMN_SYNC_SP_P   ( r->stack_ptr = sp )
#define VMN_SYNC_IN_P   ( sp = r->stack_ptr )
#define VMN_SYNC_TOP_P  ( ( void ) 0 )

#define VMN_SYNC_OUT_L  ( r->stack_ptr = vmn_copy_out( r->stack + 1, vs, sp - vs ) )
#define VMN_SYNC_SP_L   ( r->stack_ptr = r->stack + 1 + ( sp - vs ) )
#define VMN_SYNC_IN_L   ( ( void ) 0 )
#define VMN_SYNC_TOP_L  ( sp[-1] = r->stack_ptr[-1] )

#ifndef VMN_MODE
#define VMN_MODE P
#endif

/* The parameters of a system function or a process, n. In mode L, bgdc
 * writes the number it compiled with as vmn_np, a constant, so that every
 * index of vs[] is one; the runtime checks that it has the same. */
#define VM_NPARAMS( n )         VMN_CAT( VMN_NPARAMS_, VMN_MODE )( n )
#define VMN_NPARAMS_P( n )      ( n )
#define VMN_NPARAMS_L( n )      ( ( void )( ( n ) == vmn_np || ( vmn_bad_params( r, ( n ), vmn_np ), 0 ) ), vmn_np )

#if defined( __GNUC__ ) || defined( __clang__ )
__attribute__(( noreturn ))
#endif
static inline void vmn_bad_params( INSTANCE * r, int got, int compiled )
{
    fprintf( stderr, "ERROR: Runtime error in %s(%d) - a call takes %d parameters here and %d in the compiled game\n", r->proc->name, LOCDWORD( r, PROCESS_ID ), got, compiled ) ;
    exit( 0 ) ;
}

/* Mode L's values out to r->stack; returns the new top. n is a constant once
 * the C compiler has followed sp = vs + <depth>: the switch then leaves one
 * store per value, every one at a constant index of vs[]. Then vs[] need
 * not live in memory, and the compiler can keep it in registers: GCC keeps
 * it in memory if anything takes it at an index it does not know (a memcpy
 * or a loop). Deeper stacks than the cases take the loop. */
#define VMN_COPY_CASE( k )  case ( k ) + 1: to[( k )] = vs[( k )] ; /* fall through */

static inline intptr_t * vmn_copy_out( intptr_t * to, const intptr_t * vs, ptrdiff_t n )
{
    ptrdiff_t k ;
    switch ( n )
    {
        default:
            for ( k = 0; k < n; k++ ) to[k] = vs[k] ;
            break ;
        VMN_COPY_CASE( 15 ) VMN_COPY_CASE( 14 ) VMN_COPY_CASE( 13 ) VMN_COPY_CASE( 12 )
        VMN_COPY_CASE( 11 ) VMN_COPY_CASE( 10 ) VMN_COPY_CASE( 9 ) VMN_COPY_CASE( 8 )
        VMN_COPY_CASE( 7 ) VMN_COPY_CASE( 6 ) VMN_COPY_CASE( 5 ) VMN_COPY_CASE( 4 )
        VMN_COPY_CASE( 3 ) VMN_COPY_CASE( 2 ) VMN_COPY_CASE( 1 ) VMN_COPY_CASE( 0 )
        case 0:
            break ;
    }
    return to + n ;
}

#include "vm_ops.h"

/* A translated process (BGD_NATIVE_PROC) and bgd_native_register are
 * bgdcore's (bgc_program.h, core/bgdcore/src/native.c). */

/* Locals of every translated function: the interpreter's, plus the code base
 * and, in mode L, the stack values (VMN_LOCALS_L( size )). */
#define VMN_LOCALS                                                              \
    intptr_t * sp = r->stack_ptr ;                                              \
    VMN_LOCALS_COMMON

#define VMN_LOCALS_L( size )                                                    \
    intptr_t vs[( size )] ;                                                     \
    intptr_t * sp = vs ;                                                        \
    VMN_LOCALS_COMMON

#define VMN_LOCALS_COMMON                                                       \
    int * const code = r->code ;                                                \
    int * ptr = r->codeptr ;                                                    \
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

/* Not an instruction start of this process: let the interpreter run it.
 * VMN_FALLBACK_MEM when r->stack is already canonical (mode L's entry).
 * A game built without the interpreter (BGD_STANDALONE) reports it and ends
 * the process instead (bgd_native_no_interpreter, bgdcore's native.c). */
#ifdef BGD_STANDALONE
#define VMN_INTERPRET( r )  bgd_native_no_interpreter( r )
#else
#define VMN_INTERPRET( r )  instance_go_interpret( r )
#endif

#define VMN_FALLBACK( off )                                                     \
    do { VM_SYNC_OUT ; r->codeptr = code + ( off ); return VMN_INTERPRET( r ); } while ( 0 )

#define VMN_FALLBACK_MEM( off )                                                 \
    do { r->codeptr = code + ( off ); return VMN_INTERPRET( r ); } while ( 0 )

/* Mode L's entry at instruction off, whose depth is d: the interpreter runs
 * it if the stack is not that deep (an ONEXIT entered in the middle of an
 * expression, say); VMN_LOAD then takes the values, one by one. */
#ifdef BGD_STANDALONE
/* Without the interpreter: a deeper stack keeps its top d values. Only an
 * ONEXIT is entered so, below the values of the expression the process died
 * in, which never goes on; the interpreter would leave them there unread. */
#define VMN_CHECK_DEPTH( off, d )                                               \
    do {                                                                        \
        if ( r->stack_ptr > r->stack + 1 + ( d ) )                              \
        {                                                                       \
            memmove( r->stack + 1, r->stack_ptr - ( d ), ( d ) * sizeof( *r->stack ) ) ; \
            r->stack_ptr = r->stack + 1 + ( d ) ;                               \
        }                                                                       \
        if ( r->stack_ptr != r->stack + 1 + ( d ) ) VMN_FALLBACK_MEM( off ) ;   \
    } while ( 0 )
#else
#define VMN_CHECK_DEPTH( off, d )                                               \
    do { if ( r->stack_ptr != r->stack + 1 + ( d ) ) VMN_FALLBACK_MEM( off ) ; } while ( 0 )
#endif

#define VMN_LOAD( k )       ( vs[( k )] = r->stack[( k ) + 1] )   /* value k; bgdc writes one per value */

/* The checks at the top of the interpreter loop, before instruction off.
 * VMN_STEP_ENTRY on entry, before mode L has taken any value. */
#define VMN_STEP( off )         VMN_STEP_( off, VMN_CAT( VMN_STACK_CHECK_, VMN_MODE ), VM_SYNC_OUT )
#define VMN_STEP_ENTRY( off )   VMN_STEP_( off, ( void ) 0, ( void ) 0 )

#define VMN_STEP_( off, check, sync )                                           \
    do {                                                                        \
        check ;                                                                 \
        if ( must_exit ) { sync ; ptr = code + ( off ); goto vmn_leave; }       \
        status = LOCDWORD( r, STATUS );                                         \
        if (( status & ~STATUS_WAITING_MASK ) == STATUS_KILLED || ( status & STATUS_WAITING_MASK ) ) \
        {                                                                       \
            sync ;                                                              \
            ptr = r->codeptr = code + ( off );                                  \
            return_value = LOCDWORD( r, PROCESS_ID );                           \
            goto vmn_leave;                                                     \
        }                                                                       \
    } while ( 0 )

/* Mode L's depths are worked out, and never below zero. */
#define VMN_STACK_CHECK_L   ( ( void ) 0 )
#define VMN_STACK_CHECK_P                                                       \
    do {                                                                        \
        if ( VM_SP < r->stack )                                                 \
        {                                                                       \
            fprintf( stderr, "ERROR: Runtime error in %s(%d) - Critical Stack Problem StackBase=%p StackPTR=%p\n", r->proc->name, LOCDWORD( r, PROCESS_ID ), (void *)r->stack, (void *)VM_SP ) ; \
            exit( 0 );                                                          \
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

/* END and RETURN inside a CALL label: jump back to the pushed offset. Mode L
 * is never used for code with CALL label (the depth would vary). */
#define VMN_SUBRETURN()     VMN_CAT( VMN_SUBRETURN_, VMN_MODE )()

#define VMN_SUBRETURN_P()                                                       \
    do { ptr = code + *--VM_SP ; r->call_level-- ; goto vmn_dispatch ; } while ( 0 )

#define VMN_SUBRETURN_L()                                                       \
    do {                                                                        \
        fprintf( stderr, "ERROR: Runtime error in %s(%d) - native code returned from a CALL label it has none of\n", r->proc->name, LOCDWORD( r, PROCESS_ID ) ) ; \
        exit( 0 );                                                              \
    } while ( 0 )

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
        {                                                                       \
            const int vmn_n = VM_NPARAMS( proc->params ) ;                      \
            for ( n = 0; n < vmn_n; n++ )                                       \
                PRIDWORD( i, 4 * n ) = VM_SP[-vmn_n + n] ;                      \
            VM_SP -= vmn_n ;                                                    \
        }                                                                       \
        LOCDWORD( r, STATUS ) |= STATUS_WAITING_MASK;                           \
        i->called_by = r;                                                       \
        if ( is_call )                                                          \
        {                                                                       \
            r->stack[0] |= STACK_RETURN_VALUE;                                  \
            VM_SP++;                                                     \
            VM_SYNC_OUT ;                                                       \
            *VM_SP = instance_executor( i );                                    \
            VM_SYNC_TOP ;                                                       \
        }                                                                       \
        else                                                                    \
        {                                                                       \
            r->stack[0] &= ~STACK_RETURN_VALUE;                                 \
            VM_SYNC_OUT ;                                                       \
            instance_executor( i );                                             \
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
        VM_SYNC_OUT ;                                                           \
        goto vmn_leave ;                                                        \
    } while ( 0 )

#define VMN_END( off )                                                          \
    do {                                                                        \
        if ( r->call_level > 0 ) VMN_SUBRETURN();                               \
        if ( LOCDWORD( r, STATUS ) != STATUS_DEAD ) LOCDWORD( r, STATUS ) = STATUS_KILLED ; \
        ptr = code + ( off ) ;                                                  \
        VM_SYNC_OUT ;                                                           \
        goto vmn_leave ;                                                        \
    } while ( 0 )

#define VMN_RETURN( off )                                                       \
    do {                                                                        \
        if ( r->call_level > 0 ) VMN_SUBRETURN();                               \
        if ( LOCDWORD( r, STATUS ) != STATUS_DEAD ) LOCDWORD( r, STATUS ) = STATUS_KILLED ; \
        VM_SP-- ;                                                        \
        return_value = *VM_SP ;                                          \
        ptr = code + ( off ) ;                                                  \
        VM_SYNC_OUT ;                                                           \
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
