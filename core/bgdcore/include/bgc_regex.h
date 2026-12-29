/*
 *  Copyright (C) 2006-2019 SplinterGU (Fenix/BennuGD)
 *  Copyright (C) 2002-2006 Fenix Team (Fenix)
 *  Copyright (C) 1999-2002 José Luis Cebrián Pagüe (Fenix)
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

#ifndef __BGC_REGEX_H
#define __BGC_REGEX_H

/* mod_regex's REGEX, REGEX_REPLACE, SPLIT and JOIN, with the bundled GNU regex
   (POSIX minimal extended syntax). The module keeps the REGEX_REG globals and
   the runtime's strings; these give positions and C strings. */

#define BGC_REGEX_REGS 16

/* The registers of a match: register n is str[start[n]] to str[end[n]] (-1 if
   the group took no part), for n below count (the groups + 1, at most 16). */
typedef struct
{
    int count ;
    int start[BGC_REGEX_REGS] ;
    int end[BGC_REGEX_REGS] ;
} bgc_regex_regs ;

/* The position of reg's first match in str, without regard to letter case, or
   -1 (no match, or reg does not compile). regs gets its registers on a match. */
extern int    bgc_regex_search( const char * reg, const char * str, bgc_regex_regs * regs ) ;

/* str with each match of reg replaced by rep, where \0 to \9 stand for the
   match's registers, as a new malloc'd string; str itself if reg does not
   compile. first gets the first match's registers (count 0 if none). */
extern char * bgc_regex_replace( const char * reg, const char * rep, const char * str, bgc_regex_regs * first ) ;

/* Splits str at each match of reg into at most max pieces, giving each to
   piece( ctx, text, length ); returns the number of pieces, 0 if reg does not
   compile. */
typedef void ( * bgc_regex_piece )( void * ctx, const char * text, int length ) ;
extern int    bgc_regex_split( const char * reg, const char * str, int max, bgc_regex_piece piece, void * ctx ) ;

/* The count strings joined with sep between them, as a new malloc'd string. */
extern char * bgc_str_join( const char * sep, const char * const * parts, int count ) ;

#endif
