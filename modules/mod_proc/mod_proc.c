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

#include <stdlib.h>
#include <stdio.h>

#include "bgdrtm.h"

#include "bgddl.h"
#include "dlvaracc.h"
#include "instance.h"

#include "xstrings.h"

#include "mod_proc.h"     /* the signals (bgdcore's bgc_signals.h) */

/* ----------------------------------------------------------------- */

enum
{
    PROCESS_ID = 0,
    PROCESS_TYPE,
    STATUS,
    ID_SCAN,
    TYPE_SCAN,
    CONTEXT,
    SIGNAL_ACTION
} ;

/* ----------------------------------------------------------------- */
/* Son las variables que se desea acceder.                           */
/* El interprete completa esta estructura, si la variable existe.    */
/* (usada en tiempo de ejecución)                                    */
DLVARFIXUP __bgdexport( mod_proc, locals_fixup )[]  =
{
    /* Nombre de variable local, offset al dato, tamaño del elemento, cantidad de elementos */
    { "id", NULL, -1, -1 },
    { "reserved.process_type", NULL, -1, -1 },
    { "reserved.status", NULL, -1, -1 },
    { "mod_proc_reserved.id_scan", NULL, -1, -1 },
    { "mod_proc_reserved.type_scan", NULL, -1, -1 },
    { "mod_proc_reserved.context", NULL, -1, -1 },
    { "mod_proc_reserved.signal_action", NULL, -1, -1 },
    { NULL, NULL, -1, -1 }
};

/* ----------------------------------------------------------------- */

/* Where mod_proc_reserved is in the locals (resolved as the module loads). */
static BGC_PROC_LOCALS * locals( void )
{
    static BGC_PROC_LOCALS l ;
    l.id_scan       = ( intptr_t ) mod_proc_locals_fixup[ID_SCAN].data_offset ;
    l.type_scan     = ( intptr_t ) mod_proc_locals_fixup[TYPE_SCAN].data_offset ;
    l.context       = ( intptr_t ) mod_proc_locals_fixup[CONTEXT].data_offset ;
    l.signal_action = ( intptr_t ) mod_proc_locals_fixup[SIGNAL_ACTION].data_offset ;
    return &l ;
}

/* ----------------------------------------------------------------- */

void __bgdexport( mod_proc, process_exec_hook )( INSTANCE * r )
{
    bgc_proc_scan_reset( locals(), r );
}

/* ----------------------------------------------------------------- */
/* Interacción entre procesos (the engine is bgdcore's, bgc_proc.h) */

/* --------------------------------------------------------------------------- */
/** EXIT ()
 *  Leaves the program at next frame
 */

/* ----------------------------------------------------------------- */

/**
 * @brief Ends the program with exit code 0.
 * @return 1
 */
static int modproc_exit_0( INSTANCE * my, intptr_t * params )
{
    bgc_proc_exit( NULL, 0, 0 );
    return 1 ;
}

/* ----------------------------------------------------------------- */

/**
 * @brief Prints a message to the standard output and ends the program with
 * exit code 0.
 * @param message Text printed, followed by a new line
 * @return 1
 */
static int modproc_exit_1( INSTANCE * my, intptr_t * params )
{
    bgc_proc_exit( string_get( params[0] ), 0, 0 );
    string_discard( params[0] );
    return 1 ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Kills every process, prints a message to the standard output and
 * ends the program with the given exit code.
 * @param message Text printed, followed by a new line
 * @param code Exit code of the program
 * @return 1
 */
static int modproc_exit( INSTANCE * my, intptr_t * params )
{
    bgc_proc_exit( string_get( params[0] ), params[1], 1 );
    string_discard( params[0] );
    return 1 ;
}

/* ----------------------------------------------------------------- */

/**
 * @brief Tells whether a process, or any process of a type, is alive
 * (running, sleeping or frozen).
 * @param id Process identifier, or a process type
 * @return 1 if alive, 0 if not or if the identifier is 0
 */
static int modproc_running( INSTANCE * my, intptr_t * params )
{
    return bgc_proc_exists( params[0] );
}

/* ----------------------------------------------------------------- */

/**
 * @brief Sends a signal to a process, to every process of a type, or with
 * ALL_PROCESS to every process but the caller.
 *
 * S_KILL kills, S_WAKEUP wakes up, S_SLEEP puts to sleep and S_FREEZE freezes
 * the process. A process ignores a signal it set to S_IGN with SIGNAL_ACTION,
 * unless the signal adds S_FORCE (S_KILL_FORCE, ...). Adding S_TREE
 * (S_KILL_TREE, ...) also sends the signal to all the descendants of the
 * process; with ALL_PROCESS, S_TREE is dropped. Dead or killed processes are
 * not changed.
 * @param id Process identifier, a process type, or ALL_PROCESS
 * @param signal Signal: S_KILL, S_WAKEUP, S_SLEEP or S_FREEZE, plus optionally
 * S_FORCE and S_TREE
 * @return 0 for a process type or ALL_PROCESS, 1 for a process identifier
 * (even if no such process exists)
 */
static int modproc_signal( INSTANCE * my, intptr_t * params )
{
    return bgc_proc_signal( locals(), my, params[0], params[1] );
}

/* ----------------------------------------------------------------- */

/**
 * @brief Sets whether the calling process ignores a signal or obeys it.
 * Signals with S_FORCE can't be ignored.
 * @param signal S_KILL, S_WAKEUP, S_SLEEP, S_FREEZE or their S_TREE variants
 * (S_KILL_TREE, ...); other values do nothing
 * @param action S_IGN to ignore the signal, S_DFL to obey it
 * @return 1
 */
static int modproc_signal_action( INSTANCE * my, intptr_t * params )
{
    bgc_proc_signal_action( locals(), my, params[0], params[1] );
    return 1 ;
}

/* ----------------------------------------------------------------- */

/**
 * @brief Sets whether a process, every process of a type, or with
 * ALL_PROCESS every process, ignores a signal or obeys it.
 * Signals with S_FORCE can't be ignored.
 * @param id Process identifier, a process type, or ALL_PROCESS
 * @param signal S_KILL, S_WAKEUP, S_SLEEP, S_FREEZE or their S_TREE variants
 * (S_KILL_TREE, ...); other values do nothing
 * @param action S_IGN to ignore the signal, S_DFL to obey it
 * @return 0 for a process type or ALL_PROCESS, 1 for a process identifier
 */
static int modproc_signal_action3( INSTANCE * my, intptr_t * params )
{
    return bgc_proc_signal_action_of( locals(), params[0], params[1], params[2] );
}

/* ----------------------------------------------------------------- */

/**
 * @brief Kills every process except the calling one, ignoring SIGNAL_ACTION.
 * @return 1
 */
static int modproc_let_me_alone( INSTANCE * my, intptr_t * params )
{
    bgc_proc_let_me_alone( my );
    return 1 ;
}

/* ----------------------------------------------------------------- */

/**
 * @brief Finds the processes of a type, one per call: each call returns the
 * next alive (running, sleeping or frozen) process, including the caller.
 *
 * The search starts over when the type changes and each time the calling
 * process resumes after FRAME.
 * @param type Process type, or 0 for processes of any type
 * @return Process identifier, or 0 when there are no more
 */
static int modproc_get_id( INSTANCE * my, intptr_t * params )
{
    return bgc_proc_get_id( locals(), my, params[0] );
}

/* ----------------------------------------------------------------- */

/**
 * @brief The status of a process.
 * @param id Process identifier
 * @return STATUS_DEAD, STATUS_KILLED, STATUS_RUNNING, STATUS_SLEEPING or
 * STATUS_FROZEN, plus STATUS_WAITING while it waits for a process or function it called;
 * 0 if the identifier is 0 or no such process exists
 */
static int modproc_get_status( INSTANCE * my, intptr_t * params )
{
    return bgc_proc_get_status( params[0] );
}

/* ----------------------------------------------------------------- */
/* exports                                                           */
/* ----------------------------------------------------------------- */

#include "mod_proc_exports.h"

/* ----------------------------------------------------------------- */
