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

/* --------------------------------------------------------------------------- */

/* The libgrbase module: its exports and the script's ALPHA_STEPS global over
   the bitmaps library in bgdcore (core/bgdcore/src/gfx). */

#include "bgddl.h"
#include "dlvaracc.h"

#include "libgrbase.h"

/* --------------------------------------------------------------------------- */
/* The globals the module reads: the interpreter fills the table.              */

enum {
    ALPHA_STEPS = 0
};

DLVARFIXUP __bgdexport( libgrbase, globals_fixup )[] =
{
    /* Nombre de variable global, puntero al dato, tamaño del elemento, cantidad de elementos */
    { "alpha_steps" , NULL, -1, -1 },
    { NULL , NULL, -1, -1 }
};

/* The steps of the alpha tables, when bgdcore makes them (gr_alpha8, gr_alpha16). */
static int libgrbase_alpha_steps( void )
{
    return GLODWORD( libgrbase, ALPHA_STEPS );
}

/* --------------------------------------------------------------------------- */
/* Module initialization                                                       */

void __bgdexport( libgrbase, module_initialize )()
{
    gr_alpha_steps = libgrbase_alpha_steps;
    gr_base_init();
}

/* --------------------------------------------------------------------------- */

#include "libgrbase_exports.h"

/* --------------------------------------------------------------------------- */
