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
 * of the locals every instance starts from. bgdrtm fills the model from the
 * DCB (dcbr.c), fills the hooks as it loads the modules (sysprocs.c) and
 * gives the scheduler its way to run a process (the bytecode interpreter).
 */

#ifndef __BGC_PROC_H
#define __BGC_PROC_H

#include <commons_defs.h>   /* STATUS_* */

#include "instance.h"
#include "sysprocs_st.h"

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

#endif
