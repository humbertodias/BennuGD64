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
 * The program (doc/native.md): its processes (procs, PROCDEF), its globals,
 * its types and variables by name (the varspaces of the DCB_HEADER dcb),
 * its identifiers and the system functions it calls, read from the DCB
 * (dcbr.c). The copies of structs that hold strings (copy.c) and
 * SAVE and LOAD (varspace_file.c) walk its types.
 */

#ifndef __BGC_PROGRAM_H
#define __BGC_PROGRAM_H

#include "dcb.h"            /* dcb, getid, getid_name */
#include "i_procdef.h"      /* PROCDEF, procdef_get, procdef_get_by_name */
#include "files.h"
#include "varspace_file.h"  /* savetypes, loadtypes... */

/* ---------------------------------------------------------------------- */

extern void * globaldata ;              /* the globals */

extern PROCDEF * procs ;                /* the processes, by type */
extern PROCDEF * mainproc ;
extern int procdef_count ;

/* The system functions the program calls, by name and code (the code a
 * SYSCALL carries). */
extern DCB_SYSPROC_CODE2 * sysproc_code_ref ;

/* Reads a DCB (dcbr.c) into the model: from a file, from an open file at
 * an offset (a DCB after a stub), or from memory. 0 if it is not one. */
extern int dcb_load( const char * filename ) ;
extern int dcb_load_from( file * fp, const char * dcbname, int offset ) ;
extern int dcb_load_mem( const void * data, int size, const char * name ) ;

/* One process translated to C by bgdc --native, matched with the loaded
 * one by index, code size and a hash of the code (native.c). */
typedef struct
{
    const char * name ;
    int          index ;
    int          code_size ;    /* words */
    uint32_t     code_hash ;    /* FNV-1a over the code words */
    int       ( * func )( INSTANCE * ) ;
}
BGD_NATIVE_PROC ;

/* Gives each loaded process that matches its translation its function. */
extern void     bgd_native_register( const BGD_NATIVE_PROC * table, int count ) ;
extern uint32_t bgd_native_code_hash( const int * code, int words ) ;

/* Where a translated process would go on in the interpreter, in a game
 * built without it (BGD_STANDALONE): reports it and ends the process. */
extern int bgd_native_no_interpreter( INSTANCE * r ) ;

/* The struct copy of the language: nvars variables of the type var, reps
 * times, from src to dst, each string used once more (copy.c). */
extern int copytypes( void * dst, void * src, DCB_TYPEDEF * var, int nvars, int reps ) ;

/* ---------------------------------------------------------------------- */

#endif
