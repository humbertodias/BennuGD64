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
 * The modules a program imports: what one gives (BGC_MODULE), registered
 * with bgc_module_load in the order of the imports; bgc_modules_ready then
 * gives each system function the code the program calls it by and starts
 * the modules. Whoever has the modules hands them over: bgdrtm finds them
 * as shared libraries or in the static table of fake_dl.h
 * (core/bgdrtm/src/sysprocs.c).
 */

#ifndef __BGC_MODULES_H
#define __BGC_MODULES_H

#include "bgddl.h"      /* DLVARFIXUP, DLSYSFUNCS, HOOK */
#include "bgc_proc.h"   /* the hooks of the processes */

/* ---------------------------------------------------------------------- */

typedef struct
{
    const char      * name ;
    DLVARFIXUP      * globals_fixup ;       /* its variables, by name */
    DLVARFIXUP      * locals_fixup ;
    DLSYSFUNCS      * functions_exports ;   /* its functions */
    FN_HOOK           module_initialize ;
    FN_HOOK           module_finalize ;
    INSTANCE_HOOK     instance_create_hook ;
    INSTANCE_HOOK     instance_destroy_hook ;
    INSTANCE_HOOK     instance_pre_execute_hook ;
    INSTANCE_HOOK     instance_pos_execute_hook ;
    INSTANCE_HOOK     process_exec_hook ;
    HOOK            * handler_hooks ;       /* at each frame's end */
} BGC_MODULE ;

/* Resolves the module's variables in the loaded program, adds its functions
 * and its hooks. */
extern void bgc_module_load( const BGC_MODULE * m ) ;

/* After the last module: the codes of the system functions (the program's
 * table, sysproc_code_ref), the frame hooks by priority, and each module's
 * module_initialize. */
extern void bgc_modules_ready( void ) ;

extern void sysproc_add_tab( DLSYSFUNCS * functions_exports ) ;
extern char * sysproc_name( int code ) ;
extern int compare_priority( const HOOK * a1, const HOOK * a2 ) ;

extern FN_HOOK * module_initialize_list ;
extern int module_initialize_allocated ;
extern int module_initialize_count ;

extern FN_HOOK * module_finalize_list ;
extern int module_finalize_allocated ;
extern int module_finalize_count ;

/* ---------------------------------------------------------------------- */

#endif
