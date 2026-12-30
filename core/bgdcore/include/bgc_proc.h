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
 * The processes (doc/native.md): the instances with their memory and their
 * lists (proc/instance.c), the scheduler that runs one FRAME of every
 * process (proc/scheduler.c), the hooks the modules give them, and the model
 * of the locals every instance starts from. The DCB's reader fills the
 * model (dcbr.c), the modules' registration the hooks (modules.c), and
 * bgdrtm gives the scheduler its way to run a process (the bytecode
 * interpreter).
 */

#ifndef __BGC_PROC_H
#define __BGC_PROC_H

#include <commons_defs.h>   /* STATUS_* */

#include "instance.h"
#include "sysprocs_st.h"
#include "bgc_signals.h"

/* ---------------------------------------------------------------------- */
/* The model of the locals: their initial values, their size, and where    */
/* their strings are (offsets into the locals).                            */

extern void * localdata ;
extern int    local_size ;
extern int  * localstr ;
extern int    local_strings ;

/* ---------------------------------------------------------------------- */
/* The hooks of the modules.                                               */

extern HOOK * handler_hook_list ;                   /* each frame's end */
extern int handler_hook_allocated ;
extern int handler_hook_count ;

extern INSTANCE_HOOK * instance_pre_execute_hook_list ;
extern int instance_pre_execute_hook_allocated ;
extern int instance_pre_execute_hook_count ;

extern INSTANCE_HOOK * instance_pos_execute_hook_list ;
extern int instance_pos_execute_hook_allocated ;
extern int instance_pos_execute_hook_count ;

extern INSTANCE_HOOK * instance_create_hook_list ;
extern int instance_create_hook_allocated ;
extern int instance_create_hook_count ;

extern INSTANCE_HOOK * instance_destroy_hook_list ;
extern int instance_destroy_hook_allocated ;
extern int instance_destroy_hook_count ;

extern INSTANCE_HOOK * process_exec_hook_list ;     /* before each run */
extern int process_exec_hook_allocated ;
extern int process_exec_hook_count ;

/* ---------------------------------------------------------------------- */
/* The scheduler.                                                          */

/* Runs one FRAME of every process; 0 when the program ends. */
extern int instance_go_one_turn( void ) ;

/* Runs one process until its FRAME or its end, giving what it returns.
 * By default, its native function only (a process translated to C);
 * bgdrtm sets instance_go, which runs the bytecode for the rest. */
extern int ( * instance_executor )( INSTANCE * r ) ;
extern int instance_run_native( INSTANCE * r ) ;

/* Leaves an instance that stopped at ptr (a FRAME, a RETURN, its END):
 * gives a waiting caller the value, runs ONEXIT or destroys a finished
 * one, runs the post-execute hooks. Gives return_value. */
extern int instance_go_leave( INSTANCE * r, int * ptr, int return_value ) ;

/* After the hooks at each frame's end, with how many ran (bgdrtm: the
 * traces of the IDE integrations). May be NULL. */
extern void ( * scheduler_frame_end )( int hooks ) ;

/* Whether the hooks at a frame's end may run yet (PS2: not before the
 * video mode is set). NULL: always. */
extern int ( * scheduler_hooks_ready )( void ) ;

/* The ending and the debugger. */
extern int exit_value ;
extern int must_exit ;
extern int debug_mode ;
extern int force_debug ;
extern int debug_next ;
extern int trace_sentence ;
extern INSTANCE * trace_instance ;

/* ---------------------------------------------------------------------- */
/* mod_proc's engine (proc/signals.c): signals and what processes ignore   */
/* of them, GET_ID, EXISTS, GET_STATUS, LET_ME_ALONE and EXIT. The module  */
/* reads the parameters and the strings.                                   */

/* Where mod_proc's own locals (mod_proc_reserved) are in an instance's
 * locals: offsets that the runtime resolves by name from the DCB as it
 * loads the module (its locals_fixup). */
typedef struct
{
    intptr_t id_scan ;          /* the last process GET_ID(0) gave */
    intptr_t type_scan ;        /* the type GET_ID scans */
    intptr_t context ;          /* where the scan of that type is */
    intptr_t signal_action ;    /* the signals the process ignores (SMASK_*) */
} BGC_PROC_LOCALS ;

/* Before a process runs: its scans of GET_ID start over. */
extern void bgc_proc_scan_reset( const BGC_PROC_LOCALS * l, INSTANCE * r ) ;

/* Sends a signal to a process, to every process of a type, or with
 * ALL_PROCESS to all but my (S_TREE dropped). Returns 1 for a process
 * identifier (even with no such process), 0 for a type or ALL_PROCESS. */
extern int bgc_proc_signal( const BGC_PROC_LOCALS * l, INSTANCE * my, int id, int signal ) ;

/* Whether i ignores (S_IGN) or obeys (S_DFL) a signal; S_FORCE can't be
 * ignored. Other signals or actions do nothing. */
extern void bgc_proc_signal_action( const BGC_PROC_LOCALS * l, INSTANCE * i, int signal, int action ) ;

/* The same for a process, every process of a type, or ALL_PROCESS (my
 * included). Returns 1 for a process identifier, 0 otherwise. */
extern int bgc_proc_signal_action_of( const BGC_PROC_LOCALS * l, int id, int signal, int action ) ;

/* Whether a process, or any of a type, is alive (running, sleeping or
 * frozen). 0 for 0. */
extern int bgc_proc_exists( int id ) ;

/* The next live process of a type after the last one my got, or with 0
 * the next of all; 0 at the end. */
extern int bgc_proc_get_id( const BGC_PROC_LOCALS * l, INSTANCE * my, int type ) ;

/* A process state (STATUS_*), 0 if none. */
extern int bgc_proc_get_status( int id ) ;

/* Kills every process but my, which runs even if asleep or frozen. */
extern void bgc_proc_let_me_alone( INSTANCE * my ) ;

/* Ends the program at the end of this frame with a code: kills every
 * process first if kill_all, prints the message with a new line if any. */
extern void bgc_proc_exit( const char * message, int code, int kill_all ) ;

/* ---------------------------------------------------------------------- */
/* mod_timers' engine (proc/timers.c).                                     */

/* Moves the timers (hundredths of a second) on to the clock now, in
 * milliseconds. A timer the script changed since the last call goes on from
 * its new value. Up to BGC_TIMERS timers, all of them at once. */
#define BGC_TIMERS  10
extern void bgc_timers_advance( int * timer, int now_ms ) ;

/* ---------------------------------------------------------------------- */

#endif
