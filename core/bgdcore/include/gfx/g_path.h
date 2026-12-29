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

#ifndef __G_PATH_H
#define __G_PATH_H

#include "libgrbase.h"

/* --------------------------------------------------------------------------- */

#define PF_NODIAG       1
#define PF_REVERSE      2

/* Path finding on an 8-bit bitmap whose pixels at or above the wall value
   block the way (src/gfx/g_path.c). gr_path_find: 1 when a path was found;
   gr_path_get gives its points one by one; gr_path_wall sets the wall value
   (1 and above) and returns it. */

extern int gr_path_find( GRAPH * bitmap, int sx, int sy, int dx, int dy, int options );
extern int gr_path_get( int * x, int * y );
extern int gr_path_wall( int n );

#endif
