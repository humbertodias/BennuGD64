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
 * The scheduler: one FRAME of every process, by priority, with the frame
 * hooks of the modules (instance_go_one_turn), and the loop of frames until
 * the last process ends (instance_go_all; the web has its own,
 * ports/wasm/src/interpreter_emscripten.c). Each process runs through
 * instance_executor: its native function, or, as bgdrtm sets it, the
 * bytecode (instance_go, core/bgdrtm/src/interpreter.c).
 */

#include <stdio.h>
#include <stdlib.h>

#include "bgc_proc.h"
#include "offsets.h"
#include "pslang.h"     /* MN_RETURN, MN_END */

/* ---------------------------------------------------------------------- */

int debug_mode = 0 ;

int exit_value = 0 ;
int must_exit = 0 ;

int force_debug = 0 ;
int debug_next = 0 ;

int trace_sentence  = -1;
INSTANCE * trace_instance = NULL;

/* ---------------------------------------------------------------------- */

int ( * instance_executor )( INSTANCE * r ) = instance_run_native ;
void ( * scheduler_frame_end )( int hooks ) = NULL ;
int ( * scheduler_hooks_ready )( void ) = NULL ;

/* ---------------------------------------------------------------------- */

static INSTANCE * last_instance_run = NULL;

/* ---------------------------------------------------------------------- */

/* A process translated to C runs its own function (doc/native.md). Without
 * the interpreter, a process without one ends. */
int instance_run_native( INSTANCE * r )
{
    if ( r && r->proc && r->proc->native ) return r->proc->native( r );
    return 0 ;
}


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

            instance_executor( i );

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
                /* PS2: the first turn returns no instance (priority
                 * iterator). Hooks would SDL_GetTicks / draw before SET_MODE
                 * and hang (bgdrtm_ps2_video_ready). */
                if ( scheduler_hooks_ready && !scheduler_hooks_ready() )
                    return 1;
                for ( n = 0; n < handler_hook_count; n++ )
                    handler_hook_list[n].hook();
            }
            if ( scheduler_frame_end ) scheduler_frame_end( handler_hook_count );
            /* Hook */

            return 1 ;
        }

        if ( force_debug )
            return 1 ;
    }
}

/* Leaves an instance that stopped at ptr: wakes up a waiting caller, runs ONEXIT
 * or destroys a finished instance, and runs the post-execute hooks. Shared by the
 * interpreter and the native backend; ONEXIT runs through instance_executor. */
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
            instance_executor( r );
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

/* ---------------------------------------------------------------------- */
