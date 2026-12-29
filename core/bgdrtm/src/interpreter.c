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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bgdrtm.h"
#include "dcb.h"

#include "sysprocs_p.h"
#include "pslang.h"
#include "instance.h"
#include "offsets.h"
#include "xstrings.h"
#include "bgd_lowmem.h"

#include <assert.h>
#include <stdint.h>

#include "typedef_st.h"
#include "interpreter_p.h"

#include "debugger/mode.h"
#ifdef BGD_IDE_DEBUGGER
#include "debugger/hook.h"
#define BGD_SYSCALL(r,p,id) (bgdi_debugging ? vm_syscall(r,p,id) : (p)->func(r,(r)->stack_ptr))
#else
#define BGD_SYSCALL(r,p,id) ((p)->func(r,(r)->stack_ptr))
#endif

#ifdef TARGET_PS2
#include "misc_ps2.h"
#endif

#include "vm_ops.h"

/* One case per straight-line instruction (VMOP_TABLE). A one-word instruction
 * has no argument: its macro gets 0, so ptr[1] is never read past the code. */
#define VM_INTERP_CASE( code, op, len, pop, push ) \
            case code: op( ( len ) == 2 ? ptr[1] : 0 ); ptr += ( len ); break;
#define VM_INTERP_ALIAS( code, op, len, pop, push ) case code:

/* ---------------------------------------------------------------------- */
/* Interpreter's main module                                              */
/* ---------------------------------------------------------------------- */

int debug_mode = 0 ;

int exit_value = 0 ;
int must_exit = 0 ;

int force_debug = 0 ;
int debug_next = 0 ;

int trace_sentence  = -1;
INSTANCE * trace_instance = NULL;

/* ---------------------------------------------------------------------- */

static INSTANCE * last_instance_run = NULL;

/* ---------------------------------------------------------------------- */

static int stack_dump( INSTANCE * r )
{
    register intptr_t * ptr = &r->stack[1] ;
    register int i = 0;

    while ( ptr < r->stack_ptr )
    {
        if ( i == 5 )
        {
            i = 0;
            printf( "\n" );
        }
        printf( "%08X ", ( unsigned int )( uint32_t ) *ptr++ ) ;
        i++;
    }

    return i;
}

/* ---------------------------------------------------------------------- */

/* Run until one FRAME is complete (all processes framed + hooks).
 * Returns 1 to keep going, 0 when the program should stop. */
int instance_go_one_turn( void )
{
    INSTANCE * i = NULL;
    int i_count = 0 ;
    int n;
    int status;

    if ( !first_instance )
        return 0 ;

    for ( ;; )
    {
        if ( debug_mode )
        {
            if ( handler_hook_count )
                for ( n = 0; n < handler_hook_count; n++ )
                    handler_hook_list[n].hook();
            return must_exit ? 0 : 1 ;
        }

        if ( last_instance_run )
        {
            if ( instance_exists( last_instance_run ) )
            {
                i = last_instance_run;
            }
            else
            {
                last_instance_run = NULL;
                i = instance_next_by_priority();
            }
        }
        else
        {
            i = instance_next_by_priority();
            i_count = 0 ;
        }

        while ( i )
        {
            status = LOCDWORD( i, STATUS );
            /* If instance is KILLED or DEAD or return from some debug command, then execute it again.
               No exec_hook is executed.
             */
            if ( status == STATUS_KILLED || status == STATUS_DEAD || last_instance_run )
            {
                /* Run instance */
            }
            else if ( status == STATUS_RUNNING && LOCINT32( i, FRAME_PERCENT ) < 100 )
            {
                /* Run instance */
                /* Hook */
                if ( process_exec_hook_count )
                    for ( n = 0; n < process_exec_hook_count; n++ )
                        process_exec_hook_list[n]( i );
                /* Hook */
            }
            else
            {
                i = instance_next_by_priority();
                last_instance_run = NULL;
                continue;
            }

            i_count++;

            last_instance_run = NULL;

            instance_go( i );

            if ( force_debug )
            {
                debug_mode = 1;
                last_instance_run  = trace_instance;
                break;
            }

            if ( must_exit ) break;

            i = instance_next_by_priority();
        }

        if ( must_exit ) return 0 ;

        /* If frame is complete, then update internal vars and execute main hooks. */

        if ( !i_count && !force_debug )
        {
            /* Honors the signal-changed status of the process and
             * saves so it is used in this loop the next frame
             */

            i = first_instance ;
            while ( i )
            {
                status = LOCDWORD( i, STATUS );
                if ( status == STATUS_RUNNING ) LOCINT32( i, FRAME_PERCENT ) -= 100 ;
                LOCDWORD( i, SAVED_STATUS ) = status ;

                if ( LOCINT32( i, SAVED_PRIORITY ) != LOCINT32( i, PRIORITY ) )
                {
                    LOCINT32( i, SAVED_PRIORITY ) = LOCINT32( i, PRIORITY );
                    instance_dirty( i );
                }

                i = i->next ;
            }

            if ( !first_instance ) return 0 ;

            /* Hook */
            if ( handler_hook_count )
            {
#ifdef TARGET_PS2
                /* First turn returns no instance (priority iterator). Hooks
                 * would SDL_GetTicks / draw before SET_MODE and hang. */
                if ( !bgdrtm_ps2_video_ready() )
                    return 1;
#endif
                for ( n = 0; n < handler_hook_count; n++ )
                    handler_hook_list[n].hook();
                BGD_TRACE(vm_frame());
            }
            BGD_TRACE(profile_frame());
            /* Hook */

            return 1 ;
        }

        if ( force_debug )
            return 1 ;
    }
}

#ifndef TARGET_EMSCRIPTEN
int instance_go_all()
{
    must_exit = 0 ;

    while ( first_instance )
    {
        if ( !instance_go_one_turn() )
            break ;
    }

    return exit_value;
}
#endif

/* ---------------------------------------------------------------------- */

#ifdef BGD_IDE_DEBUGGER
static int editor_execute(INSTANCE *r);
int instance_go(INSTANCE *r) {
    if (!r) return 0;
    if (!bgdi_debugging) return editor_execute(r);
    EditorCost *parent = profile_enter(r);
    int result = editor_execute(r);
    profile_leave(parent);
    return result;
}
static int editor_execute(INSTANCE *r)
#else
/* A process translated to C by the native backend (doc/native.md) runs its own
 * function; the rest run the bytecode. */
int instance_go( INSTANCE * r )
{
    if ( r && r->proc && r->proc->native ) return r->proc->native( r );
    return instance_go_interpret( r );
}

int instance_go_interpret( INSTANCE * r )
#endif
{
    if ( !r ) return 0 ;

    register int * ptr = r->codeptr ;

    int n, return_value = LOCDWORD( r, PROCESS_ID ) ;
    SYSPROC * p = NULL ;
    INSTANCE * i = NULL ;
    static char buffer[16];
    char * str = NULL ;
    int status ;

    /* Pointer to the current process's code (it may be a called one) */

    int child_is_alive = 0;

    /* ------------------------------------------------------------------------------- */
    /* Restore if exit by debug                                                        */

    if ( debug > 0 )
    {
        printf( "\n>>> Instance:%s ProcID:%d StackUsed:%d/%d\n", r->proc->name,
                                                                 LOCDWORD( r, PROCESS_ID ),
                                                                 ( int )( r->stack_ptr - r->stack ),
                                                                 ( int )( r->stack[0] & ~STACK_RETURN_VALUE )
              ) ;
    }

    /* Hook */
    if ( instance_pre_execute_hook_count )
        for ( n = 0; n < instance_pre_execute_hook_count; n++ )
            instance_pre_execute_hook_list[n]( r );
    /* Hook */

    if (( r->proc->breakpoint || r->breakpoint ) && trace_instance != r ) debug_next = 1;

    trace_sentence = -1;

    while ( !must_exit )
    {
        /* If I was killed or I'm waiting status, then exit */
        status = LOCDWORD( r, STATUS );
        if (( status & ~STATUS_WAITING_MASK ) == STATUS_KILLED || ( status & STATUS_WAITING_MASK ) )
        {
            r->codeptr = ptr;
            return_value = LOCDWORD( r, PROCESS_ID );
            goto break_all ;
        }

        if ( debug_next && trace_sentence != -1 )
        {
            force_debug = 1;
            debug_next = 0;
            r->codeptr = ptr ;
            return_value = LOCDWORD( r, PROCESS_ID );
            break;
        }

        /* debug output */
        if ( debug > 0 )
        {
            if ( debug > 2 )
            {
                int c = 45 - stack_dump( r ) * 9;
                if ( debug > 1 ) printf( "%*.*s[%4u] ", c, c, "", ( unsigned int )( ptr - r->code ) ) ;
            }
            else if ( debug > 1 ) printf( "[%4u] ", ( unsigned int )( ptr - r->code ) ) ;
            mnemonic_dump( *ptr, ptr[1] ) ;
        }

        BGD_TRACE(undo_before(r, *ptr));
        switch ( *ptr )
        {
            /* Straight-line instructions: VMOP_TABLE in vm_ops.h */
            VMOP_TABLE( VM_INTERP_CASE, VM_INTERP_ALIAS )

            /* Process calls */
            case MN_CLONE:
                i = instance_duplicate( r ) ;
                if ( !i )
                {
                    fprintf( stderr, "ERROR: Runtime error in %s(%d) - Cannot clone process (out of memory or process IDs)\n", r->proc->name, LOCDWORD( r, PROCESS_ID ) ) ;
                    BGD_TRACE(editor_fault(r, "Cannot clone process"));
                    exit( 0 );
                }
                i->codeptr = ptr + 2 ;
                ptr = r->code + ptr[1] ;
                continue ;

            case MN_CALL:
            case MN_PROC:
            {
                PROCDEF * proc = procdef_get( ptr[1] ) ;

                if ( !proc )
                {
                    fprintf( stderr, "ERROR: Runtime error in %s(%d) - Unknown process\n", r->proc->name, LOCDWORD( r, PROCESS_ID ) ) ;
                    BGD_TRACE(editor_fault(r, "Unknown process"));
                    exit( 0 );
                }

                /* Process uses FRAME or locals, must create an instance */
                i = instance_new( proc, r ) ;
                if ( !i )
                {
                    fprintf( stderr, "ERROR: Runtime error in %s(%d) - Cannot create process %s (out of memory or process IDs)\n", r->proc->name, LOCDWORD( r, PROCESS_ID ), proc->name ) ;
                    BGD_TRACE(editor_fault(r, "Cannot create process"));
                    exit( 0 );
                }

                for ( n = 0; n < proc->params; n++ )
                    PRIDWORD( i, 4 * n ) = r->stack_ptr[-proc->params+n] ;

                r->stack_ptr -= proc->params ;

                /* I go to waiting status (by default) */
                LOCDWORD( r, STATUS ) |= STATUS_WAITING_MASK;
                i->called_by   = r;

                /* Run the process/function */
                if ( *ptr == MN_CALL )
                {
                    r->stack[0] |= STACK_RETURN_VALUE;
                    r->stack_ptr++;
                    *r->stack_ptr = instance_go( i );
                }
                else
                {
                    r->stack[0] &= ~STACK_RETURN_VALUE;
                    instance_go( i );
                }

                child_is_alive = instance_exists( i );

                ptr += 2 ;

                /* If the process is a function in a frame, save the stack and leave */
                /* If the process/function still running, then it is in a FRAME.
                   If the process/function is running code, then it his status is RUNNING */
                if ( child_is_alive &&
                        (
                            (( status = LOCDWORD( r, STATUS ) ) &  STATUS_WAITING_MASK ) ||
                            ( status & ~STATUS_WAITING_MASK ) == STATUS_FROZEN ||
                            ( status & ~STATUS_WAITING_MASK ) == STATUS_SLEEPING
                        )
                   )
                {
                    /* I go to sleep and return from this process/function */
                    i->called_by   = r;

                    /* Save the instruction pointer */
                    /* This instance don't run other code until the child return */
                    r->codeptr = ptr ;

                    /* If it don't was a CALL, then I set a flag in "len" for no return value */
                    if ( ptr[-2] == MN_CALL )
                        r->stack[0] |= STACK_RETURN_VALUE;
                    else
                        r->stack[0] &= ~STACK_RETURN_VALUE;

                    if ( debug_next && trace_sentence != -1 )
                    {
                        force_debug = 1;
                        debug_next = 0;
                    }
                    return 0;
                }

                /* Wake up! */
                LOCDWORD( r, STATUS ) &= ~STATUS_WAITING_MASK;
                if ( child_is_alive ) i->called_by = NULL;

                break ;
            }

            /* Jumps */
            case MN_JUMP:
                ptr = r->code + ptr[1] ;
                continue ;

            case MN_JTRUE:
                r->stack_ptr-- ;
                if ( *r->stack_ptr )
                {
                    ptr = r->code + ptr[1] ;
                    continue ;
                }
                ptr += 2 ;
                break ;

            case MN_JFALSE:
                r->stack_ptr-- ;
                if ( !*r->stack_ptr )
                {
                    ptr = r->code + ptr[1] ;
                    continue ;
                }
                ptr += 2 ;
                break ;

            case MN_JTTRUE:
                if ( r->stack_ptr[-1] )
                {
                    ptr = r->code + ptr[1] ;
                    continue ;
                }
                ptr += 2 ;
                break ;

            case MN_JTFALSE:
                if ( !r->stack_ptr[-1] )
                {
                    ptr = r->code + ptr[1] ;
                    continue ;
                }
                ptr += 2 ;
                break ;

            case MN_NCALL:
                *r->stack_ptr++ = ptr - r->code + 2 ; /* Push next address */
                ptr = r->code + ptr[1] ; /* Call function */
                r->call_level++;
                break ;

            case MN_JNOCASE:
                if ( r->cased < 1 )
                {
                    ptr = r->code + ptr[1] ;
                    continue ;
                }
                ptr += 2 ;
                break ;

            /* Process control */
            case MN_TYPE:
            {
                PROCDEF * proct = procdef_get( ptr[1] ) ;
                if ( !proct )
                {
                    fprintf( stderr, "ERROR: Runtime error in %s(%d) - Invalid type\n", r->proc->name, LOCDWORD( r, PROCESS_ID ) ) ;
                    BGD_TRACE(editor_fault(r, "Invalid type"));
                    exit( 0 );
                }
                *r->stack_ptr++ = proct->type ;
                ptr += 2 ;
                break ;
            }

            case MN_FRAME:
                LOCINT32( r, FRAME_PERCENT ) += r->stack_ptr[-1];
                r->stack_ptr-- ;
                r->codeptr = ptr + 1 ;
                return_value = LOCDWORD( r, PROCESS_ID );

                if ( !( r->proc->flags & PROC_FUNCTION ) &&
                        r->called_by && instance_exists( r->called_by ) && ( LOCDWORD( r->called_by, STATUS ) & STATUS_WAITING_MASK ) )
                {
                    /* We're returning and the parent is waiting: wake it up */
                    if ( r->called_by->stack && ( r->called_by->stack[0] & STACK_RETURN_VALUE ) )
                        r->called_by->stack_ptr[-1] = return_value;

                    LOCDWORD( r->called_by, STATUS ) &= ~STATUS_WAITING_MASK;
                    r->called_by = NULL;
                }
                goto break_all ;

            case MN_END:
                if ( r->call_level > 0 )
                {
                    ptr = r->code + *--r->stack_ptr ;
                    r->call_level--;
                    continue;
                }

                if ( LOCDWORD( r, STATUS ) != STATUS_DEAD ) LOCDWORD( r, STATUS ) = STATUS_KILLED ;
                goto break_all ;

            case MN_RETURN:
                if ( r->call_level > 0 )
                {
                    ptr = r->code + *--r->stack_ptr ;
                    r->call_level--;
                    continue;
                }

                if ( LOCDWORD( r, STATUS ) != STATUS_DEAD ) LOCDWORD( r, STATUS ) = STATUS_KILLED ;
                r->stack_ptr-- ;
                return_value = *r->stack_ptr ;
                goto break_all ;

            case MN_SENTENCE:
                BGD_TRACE(ptr = editor_sentence(r, ptr));
                trace_sentence     = ptr[1];
                trace_instance     = r;
                ptr += 2 ;
                break ;

            default:
                fprintf( stderr, "ERROR: Runtime error in %s(%d) - Mnemonic 0x%02X not implemented\n", r->proc->name, LOCDWORD( r, PROCESS_ID ), *ptr ) ;
                BGD_TRACE(editor_fault(r, "Unsupported instruction"));
                exit( 0 );
        }

        if ( r->stack_ptr < r->stack )
        {
            fprintf( stderr, "ERROR: Runtime error in %s(%d) - Critical Stack Problem StackBase=%p StackPTR=%p\n", r->proc->name, LOCDWORD( r, PROCESS_ID ), (void *)r->stack, (void *)r->stack_ptr ) ;
            BGD_TRACE(editor_fault(r, "Invalid operand stack"));
            exit( 0 );
        }

#ifdef EXIT_ON_EMPTY_STACK
        if ( r->stack_ptr == r->stack )
        {
            r->codeptr = ptr ;
            if ( LOCDWORD( r, STATUS ) != STATUS_RUNNING && LOCDWORD( r, STATUS ) != STATUS_DEAD ) break ;
        }
#endif

    }

    /* *** GENERAL EXIT *** */
break_all:
    return instance_go_leave( r, ptr, return_value );
}

/* ---------------------------------------------------------------------- */

/* Leaves an instance that stopped at ptr: wakes up a waiting caller, runs ONEXIT
 * or destroys a finished instance, and runs the post-execute hooks. Shared by the
 * interpreter and the native backend. */
int instance_go_leave( INSTANCE * r, int * ptr, int return_value )
{
    int n ;

    if ( !*ptr || *ptr == MN_RETURN || *ptr == MN_END || LOCDWORD( r, STATUS ) == STATUS_KILLED )
    {
        /* Check for waiting parent */
        if ( r->called_by && instance_exists( r->called_by ) && ( LOCDWORD( r->called_by, STATUS ) & STATUS_WAITING_MASK ) )
        {
            /* We're returning and the parent is waiting: wake it up */
            if ( r->called_by->stack && ( r->called_by->stack[0] & STACK_RETURN_VALUE ) )
                r->called_by->stack_ptr[-1] = return_value;

            LOCDWORD( r->called_by, STATUS ) &= ~STATUS_WAITING_MASK;
        }
        r->called_by = NULL;

        /* The process should be destroyed immediately, it is a function-type one */
        /* Run ONEXIT */
        if (( LOCDWORD( r, STATUS ) & ~STATUS_WAITING_MASK ) != STATUS_DEAD && r->exitcode )
        {
            LOCDWORD( r, STATUS ) = STATUS_DEAD;
            r->codeptr = r->code + r->exitcode;
            instance_go( r );
            if ( !instance_exists( r ) ) r = NULL;
        }
        else
        {
            instance_destroy( r );
            r = NULL ;
        }
    }

    /* Hook */
    if ( r && instance_pos_execute_hook_count )
    {
        for ( n = 0; n < instance_pos_execute_hook_count; n++ )
            instance_pos_execute_hook_list[n]( r );
    }
    /* Hook */
    if ( r && LOCDWORD( r, STATUS ) != STATUS_KILLED && r->first_run ) r->first_run = 0;

    if ( debug_next && trace_sentence != -1 )
    {
        force_debug = 1;
        debug_next = 0;
    }

    return return_value;
}

/* ---------------------------------------------------------------------- */
