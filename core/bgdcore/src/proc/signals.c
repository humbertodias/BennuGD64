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
 * mod_proc's engine: signals, GET_ID, EXISTS, GET_STATUS, LET_ME_ALONE and
 * EXIT (bgc_proc.h, with the constants of bgc_signals.h). The module keeps the reading of its parameters.
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include "bgc_proc.h"
#include "offsets.h"

/* ----------------------------------------------------------------- */

/* One of mod_proc's own locals (BGC_PROC_LOCALS) of an instance. */
#define PROC_LOCAL(r,off)   ( *( uint32_t * )( ( uint8_t * )( r )->locdata + ( off ) ) )

#define ALIVE(i)            ( ( LOCDWORD( i, STATUS ) & ~STATUS_WAITING_MASK ) >= STATUS_RUNNING )
#define KEEP_WAITING(i,s)   ( ( LOCDWORD( i, STATUS ) & STATUS_WAITING_MASK ) | ( s ) )

/* ----------------------------------------------------------------- */

void bgc_proc_scan_reset( const BGC_PROC_LOCALS * l, INSTANCE * r )
{
    PROC_LOCAL( r, l->type_scan ) = 0;
    PROC_LOCAL( r, l->id_scan ) = 0;
    PROC_LOCAL( r, l->context ) = 0;
}

/* ----------------------------------------------------------------- */

int bgc_proc_signal( const BGC_PROC_LOCALS * l, INSTANCE * my, int id, int signal )
{
    INSTANCE * i, * ctx;

    if ( id == ALL_PROCESS )
    {
        /* Signal all process but my */
        int myid = LOCDWORD( my, PROCESS_ID );
        int sig = ( signal >= S_TREE ) ? signal - S_TREE : signal ;
        i = first_instance ;
        while ( i )
        {
            if ( LOCDWORD( i, PROCESS_ID ) != myid && ( LOCDWORD( i, STATUS ) & ~STATUS_WAITING_MASK ) > STATUS_KILLED )
                bgc_proc_signal( l, my, LOCDWORD( i, PROCESS_ID ), sig ) ;
            i = i->next ;
        }
        return 0 ;
    }
    else if ( id < FIRST_INSTANCE_ID )
    {
        /* Signal by type */
        ctx = NULL;
        while ( ( i = instance_get_by_type( id, &ctx ) ) )
            bgc_proc_signal( l, my, LOCDWORD( i, PROCESS_ID ), signal ) ;
        return 0 ;
    }

    i = instance_get( id ) ;
    if ( i )
    {
        if (( LOCDWORD( i, STATUS ) & ~STATUS_WAITING_MASK ) > STATUS_KILLED )
        {
            uint32_t ignored = PROC_LOCAL( i, l->signal_action );

            switch ( signal )
            {
                case S_KILL:
                case S_KILL_FORCE:
                    if ( signal == S_KILL_FORCE || !( ignored & SMASK_KILL ) )
                        LOCDWORD( i, STATUS ) = STATUS_KILLED ;
                    break ;

                case S_WAKEUP:
                case S_WAKEUP_FORCE:
                    if ( signal == S_WAKEUP_FORCE || !( ignored & SMASK_WAKEUP ) )
                        LOCDWORD( i, STATUS ) = KEEP_WAITING( i, STATUS_RUNNING ) ;
                    break ;

                case S_SLEEP:
                case S_SLEEP_FORCE:
                    if ( signal == S_SLEEP_FORCE || !( ignored & SMASK_SLEEP ) )
                        LOCDWORD( i, STATUS ) = KEEP_WAITING( i, STATUS_SLEEPING ) ;
                    break ;

                case S_FREEZE:
                case S_FREEZE_FORCE:
                    if ( signal == S_FREEZE_FORCE || !( ignored & SMASK_FREEZE ) )
                        LOCDWORD( i, STATUS ) = KEEP_WAITING( i, STATUS_FROZEN ) ;
                    break ;

                case S_KILL_TREE:
                case S_KILL_TREE_FORCE:
                    if ( signal == S_KILL_TREE_FORCE || !( ignored & SMASK_KILL_TREE ) )
                        LOCDWORD( i, STATUS ) = KEEP_WAITING( i, STATUS_KILLED ) ;
                    break ;

                case S_WAKEUP_TREE:
                case S_WAKEUP_TREE_FORCE:
                    if ( signal == S_WAKEUP_TREE_FORCE || !( ignored & SMASK_WAKEUP_TREE ) )
                        LOCDWORD( i, STATUS ) = KEEP_WAITING( i, STATUS_RUNNING ) ;
                    break ;

                case S_SLEEP_TREE:
                case S_SLEEP_TREE_FORCE:
                    if ( signal == S_SLEEP_TREE_FORCE || !( ignored & SMASK_SLEEP_TREE ) )
                        LOCDWORD( i, STATUS ) = KEEP_WAITING( i, STATUS_SLEEPING ) ;
                    break ;

                case S_FREEZE_TREE:
                case S_FREEZE_TREE_FORCE:
                    if ( signal == S_FREEZE_TREE_FORCE || !( ignored & SMASK_FREEZE_TREE ) )
                        LOCDWORD( i, STATUS ) = KEEP_WAITING( i, STATUS_FROZEN ) ;
                    break ;

                default:
                    return 1 ;
            }
        }

        if ( signal >= S_TREE )
        {
            i = instance_getson( i ) ;
            while ( i )
            {
                bgc_proc_signal( l, my, LOCDWORD( i, PROCESS_ID ), signal ) ;
                i = instance_getbigbro( i )  ;
            }
        }
    }
    return 1 ;
}

/* ----------------------------------------------------------------- */

void bgc_proc_signal_action( const BGC_PROC_LOCALS * l, INSTANCE * i, int signal, int action )
{
    uint32_t mask ;

    if ( !i ) return ;

    switch ( signal )
    {
        case S_KILL:        mask = SMASK_KILL;          break ;
        case S_WAKEUP:      mask = SMASK_WAKEUP;        break ;
        case S_SLEEP:       mask = SMASK_SLEEP;         break ;
        case S_FREEZE:      mask = SMASK_FREEZE;        break ;
        case S_KILL_TREE:   mask = SMASK_KILL_TREE;     break ;
        case S_WAKEUP_TREE: mask = SMASK_WAKEUP_TREE;   break ;
        case S_SLEEP_TREE:  mask = SMASK_SLEEP_TREE;    break ;
        case S_FREEZE_TREE: mask = SMASK_FREEZE_TREE;   break ;
        default:            return ;
    }

    switch ( action )
    {
        case S_IGN: PROC_LOCAL( i, l->signal_action ) |=  mask; break ;
        case S_DFL: PROC_LOCAL( i, l->signal_action ) &= ~mask; break ;
    }
}

/* ----------------------------------------------------------------- */

int bgc_proc_signal_action_of( const BGC_PROC_LOCALS * l, int id, int signal, int action )
{
    INSTANCE * i, * ctx ;

    if ( id == ALL_PROCESS )
    {
        for ( i = first_instance ; i ; i = i->next )
            bgc_proc_signal_action( l, i, signal, action ) ;
        return 0 ;
    }
    else if ( id < FIRST_INSTANCE_ID )
    {
        ctx = NULL;
        while ( ( i = instance_get_by_type( id, &ctx ) ) )
            bgc_proc_signal_action( l, i, signal, action ) ;
        return 0 ;
    }

    i = instance_get( id ) ;
    if ( i ) bgc_proc_signal_action( l, i, signal, action ) ;

    return 1;
}

/* ----------------------------------------------------------------- */

int bgc_proc_exists( int id )
{
    INSTANCE * i, * ctx;

    if ( id == 0 ) return 0;

    if ( id >= FIRST_INSTANCE_ID )
    {
        i = instance_get( id ) ;
        return ( i && ALIVE( i ) ) ? 1 : 0;
    }

    ctx = NULL;
    while ( ( i = instance_get_by_type( id, &ctx ) ) )
        if ( ALIVE( i ) ) return 1;

    return 0;
}

/* ----------------------------------------------------------------- */

int bgc_proc_get_id( const BGC_PROC_LOCALS * l, INSTANCE * my, int type )
{
    INSTANCE * ptr = first_instance ;
    uint32_t * ctx ;

    if ( !type )
    {
        PROC_LOCAL( my, l->type_scan ) = 0 ;
        if ( PROC_LOCAL( my, l->id_scan ) )
        {
            ptr = instance_get( PROC_LOCAL( my, l->id_scan ) ) ;
            if ( ptr ) ptr = ptr->next ;
        }

        while ( ptr )
        {
            if ( ALIVE( ptr ) )
            {
                PROC_LOCAL( my, l->id_scan ) = LOCDWORD( ptr, PROCESS_ID ) ;
                return LOCDWORD( ptr, PROCESS_ID ) ;
            }
            ptr = ptr->next ;
        }
        return 0 ;
    }

    PROC_LOCAL( my, l->id_scan ) = 0 ;
    ctx = &PROC_LOCAL( my, l->context );
    PROC_LOCAL( my, l->type_scan ) = type;

    while ( ( ptr = instance_get_by_type_id( type, ctx ) ) )
        if ( ALIVE( ptr ) ) return LOCDWORD( ptr, PROCESS_ID ) ;

    return 0 ;
}

/* ----------------------------------------------------------------- */

int bgc_proc_get_status( int id )
{
    INSTANCE * i ;
    if ( !id || !( i = instance_get( id ) ) ) return 0;
    return LOCDWORD( i, STATUS ) ;
}

/* ----------------------------------------------------------------- */

void bgc_proc_let_me_alone( INSTANCE * my )
{
    INSTANCE * i ;

    for ( i = first_instance ; i ; i = i->next )
        if ( i != my && ( LOCDWORD( i, STATUS ) & ~STATUS_WAITING_MASK ) != STATUS_DEAD )
            LOCDWORD( i, STATUS ) = KEEP_WAITING( i, STATUS_KILLED ) ;

    if ( LOCDWORD( my, STATUS ) > STATUS_KILLED ) LOCDWORD( my, STATUS ) = STATUS_RUNNING;
}

/* ----------------------------------------------------------------- */

void bgc_proc_exit( const char * message, int code, int kill_all )
{
    INSTANCE * i ;

    if ( kill_all )
        for ( i = first_instance ; i ; i = i->next )
            LOCDWORD( i, STATUS ) = STATUS_KILLED ;

    if ( message )
    {
        printf( "%s\n", message );
        fflush( stdout );
    }

    exit_value = code;
    must_exit = 1 ;
}

/* ----------------------------------------------------------------- */
