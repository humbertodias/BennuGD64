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
#include <loadlib.h> /* Must be fist include */

/*
 * Finds the modules the program imports, as shared libraries in the search
 * folders or in the static table of fake_dl.h, and hands what each gives to
 * bgdcore (bgc_module_load, core/bgdcore/src/modules.c), which registers
 * them.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bgdrtm.h"
#include "xstrings.h"
#include "sysprocs_p.h"

/* ---------------------------------------------------------------------- */

/* ---------------------------------------------------------------------- */

static char * dlsearchpath[] =
{
    "modules",
    "mod",
    "mods",
    "extensions",
    "plugins",
    "data",
    NULL
};

/* ---------------------------------------------------------------------- */

void sysproc_init()
{
    void          * library = NULL ;
    const char    * filename ;
    unsigned int    n ;
    BGC_MODULE      m ;

    char soname[ __MAX_PATH ], fullsoname[ __MAX_PATH ], **spath ;

#if defined( WIN32 )
#define DLLEXT      ".dll"
#elif defined(TARGET_MAC)
#define DLLEXT      ".dylib"
#else
#define DLLEXT      ".so"
#endif

    for ( n = 0; n < dcb.data.NImports; n++ )
    {
        filename = string_get( dcb.imports[n] ) ;
        memset( &m, 0, sizeof( m ) ) ;
        m.name = filename ;

        snprintf( soname, __MAX_PATH, "%s" DLLEXT, filename );

        filename = soname ;

        /* Load library */

        if ( debug ) printf ("Loading... %s\n", filename );

        fullsoname[0] = '\0';

        library = NULL;

        spath = dlsearchpath;
        while( !library && spath && *spath )
        {
            /* A path too long for the buffer is skipped, not cut */
            if ( snprintf( fullsoname, sizeof( fullsoname ), "%s%s/%s", appexepath, *spath, filename ) < ( int ) sizeof( fullsoname ) )
                library  = dlibopen( fullsoname ) ;
            spath++;
        }

        if ( !library ) library  = dlibopen( filename ) ;

        if ( !library )
        {
            printf( "%s", dliberror() ) ;
            exit( 0 );
        }

        m.globals_fixup     = ( DLVARFIXUP * ) _dlibaddr( library, "globals_fixup" ) ;
        m.locals_fixup      = ( DLVARFIXUP * ) _dlibaddr( library, "locals_fixup" ) ;
        m.functions_exports = ( DLSYSFUNCS * ) _dlibaddr( library, "functions_exports" ) ;

        m.module_initialize = ( FN_HOOK ) _dlibaddr( library, "module_initialize" ) ;
        m.module_finalize   = ( FN_HOOK ) _dlibaddr( library, "module_finalize" ) ;

        m.instance_create_hook       = ( INSTANCE_HOOK ) _dlibaddr( library, "instance_create_hook" ) ;
        m.instance_destroy_hook      = ( INSTANCE_HOOK ) _dlibaddr( library, "instance_destroy_hook" ) ;
        m.instance_pre_execute_hook  = ( INSTANCE_HOOK ) _dlibaddr( library, "instance_pre_execute_hook" ) ;
        m.instance_pos_execute_hook  = ( INSTANCE_HOOK ) _dlibaddr( library, "instance_pos_execute_hook" ) ;
        m.process_exec_hook          = ( INSTANCE_HOOK ) _dlibaddr( library, "process_exec_hook" ) ;

        m.handler_hooks = ( HOOK * ) _dlibaddr( library, "handler_hooks" ) ;

        bgc_module_load( &m ) ;
    }

    if ( debug ) printf ("\n");

    bgc_modules_ready() ;
}

/* ---------------------------------------------------------------------- */
