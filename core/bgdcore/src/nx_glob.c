/*
 * Minimal glob(3) for newlib (Switch libnx / Dreamcast KallistiOS / Wii libogc /
 * Vita): headers exist, libc does not (or omits POSIX return codes). Enough for
 * dirs.c: GLOB_ERR | GLOB_NOSORT, fnmatch on the last path component.
 */

#include <dirent.h>
#include <errno.h>
#include <glob.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef GLOB_ABEND
#ifdef GLOB_ABORTED
#define GLOB_ABEND GLOB_ABORTED
#else
#define GLOB_ABEND 2
#endif
#endif

/* Vita/newlib glob.h has GLOB_NOMAGIC but historically no GLOB_NOMATCH. */
#ifndef GLOB_NOMATCH
#define GLOB_NOMATCH (-3)
#endif

/* A bracket class at pat ('['): the end of the class in *end; 0 if c is in
 * it. Ranges (a-z) and negation ([!...], [^...]) as in fnmatch(3); a class
 * without its ']' is a plain '['. dirs.c writes [aA] for each letter. */
static int nx_class( const char * pat, char c, const char ** end )
{
    const char * p = pat + 1;
    int negate = 0, found = 0;

    if ( *p == '!' || *p == '^' ) { negate = 1; p++; }
    if ( *p == ']' ) { found = ( c == ']' ); p++; }   /* a leading ']' is itself */
    for ( ; *p && *p != ']'; p++ )
    {
        if ( p[1] == '-' && p[2] && p[2] != ']' )
        {
            if ( ( unsigned char ) c >= ( unsigned char ) p[0] && ( unsigned char ) c <= ( unsigned char ) p[2] ) found = 1;
            p += 2;
        }
        else if ( *p == c ) found = 1;
    }
    if ( !*p )      /* no ']': a plain '[' */
    {
        *end = pat;
        return c == '[' ? 0 : 1;
    }
    *end = p;
    return found != negate ? 0 : 1;
}

/* newlib on some KOS/libnx trees has fnmatch.h but no fnmatch(). */
static int nx_fnmatch( const char * pat, const char * str )
{
    for ( ; ; pat++, str++ )
    {
        if ( *pat == '*' )
        {
            while ( *pat == '*' ) pat++;
            if ( !*pat ) return 0;
            for ( ; *str ; str++ )
                if ( nx_fnmatch( pat, str ) == 0 ) return 0;
            return 1;
        }
        if ( *pat == '?' )
        {
            if ( !*str ) return 1;
            continue;
        }
        if ( *pat == '[' )
        {
            const char * end;
            if ( !*str || nx_class( pat, *str, &end ) ) return 1;
            pat = end;
            continue;
        }
        if ( *pat != *str ) return 1;
        if ( !*pat ) return 0;
    }
}

int glob( const char * pattern, int flags, int ( * errfunc )( const char * epath, int eerrno ), glob_t * pglob )
{
    char * slash;
    char * dir;
    const char * pat;
    const char * prefix;
    DIR * dp;
    struct dirent * ent;
    size_t cap = 8;
    (void) flags;

    if ( !pattern || !pglob )
    {
        errno = EINVAL;
        return GLOB_NOSPACE;
    }

    pglob->gl_pathc = 0;
    pglob->gl_pathv = calloc( cap, sizeof( char * ) );
    if ( !pglob->gl_pathv ) return GLOB_NOSPACE;

    slash = strrchr( pattern, '/' );
    if ( slash )
    {
        size_t dlen = ( size_t )( slash - pattern ) + 1;
        dir = malloc( dlen + 1 );
        if ( !dir )
        {
            free( pglob->gl_pathv );
            pglob->gl_pathv = NULL;
            return GLOB_NOSPACE;
        }
        memcpy( dir, pattern, dlen );
        dir[dlen] = '\0';
        pat = slash + 1;
        if ( !*pat ) pat = "*";
    }
    else
    {
        dir = strdup( "." );
        pat = pattern;
        if ( !dir )
        {
            free( pglob->gl_pathv );
            pglob->gl_pathv = NULL;
            return GLOB_NOSPACE;
        }
    }

#ifdef TARGET_PS2
    if ( !strchr( dir, ':' ) )
    {
        char * mass;
        size_t n = strlen( dir ) + 8;
        const char * rel = dir;

        if ( rel[0] == '.' && ( rel[1] == '\0' || rel[1] == '/' ) )
            rel += ( rel[1] == '/' ) ? 2 : 1;
        mass = malloc( n );
        if ( !mass )
        {
            free( dir );
            globfree( pglob );
            return GLOB_NOSPACE;
        }
        snprintf( mass, n, "mass:/%s", rel );
        free( dir );
        dir = mass;
    }
#endif

    /* A pattern without a folder lists "." and gives the bare names, as
       glob(3) does: "." + name would be ".name". */
    prefix = ( !slash && !strcmp( dir, "." ) ) ? "" : dir;

    dp = opendir( dir );
    if ( !dp )
    {
        if ( errfunc && errfunc( dir, errno ) ) { free( dir ); globfree( pglob ); return GLOB_ABEND; }
        free( dir );
        globfree( pglob );
        return GLOB_NOMATCH;
    }

    while ( ( ent = readdir( dp ) ) )
    {
        char * full;
        size_t n;
        if ( ent->d_name[0] == '.' && ( ent->d_name[1] == '\0' || ( ent->d_name[1] == '.' && ent->d_name[2] == '\0' ) ) )
            continue;
        if ( nx_fnmatch( pat, ent->d_name ) != 0 ) continue;
        n = strlen( prefix ) + strlen( ent->d_name ) + 1;
        full = malloc( n );
        if ( !full )
        {
            closedir( dp );
            free( dir );
            globfree( pglob );
            return GLOB_NOSPACE;
        }
        snprintf( full, n, "%s%s", prefix, ent->d_name );
        if ( pglob->gl_pathc + 1 >= cap )
        {
            char ** nv;
            cap *= 2;
            nv = realloc( pglob->gl_pathv, cap * sizeof( char * ) );
            if ( !nv )
            {
                free( full );
                closedir( dp );
                free( dir );
                globfree( pglob );
                return GLOB_NOSPACE;
            }
            pglob->gl_pathv = nv;
        }
        pglob->gl_pathv[pglob->gl_pathc++] = full;
    }

    closedir( dp );
    free( dir );
    pglob->gl_pathv[pglob->gl_pathc] = NULL;
    return pglob->gl_pathc ? 0 : GLOB_NOMATCH;
}

void globfree( glob_t * pglob )
{
    size_t i;
    if ( !pglob || !pglob->gl_pathv ) return;
    for ( i = 0 ; i < pglob->gl_pathc ; i++ ) free( pglob->gl_pathv[i] );
    free( pglob->gl_pathv );
    pglob->gl_pathv = NULL;
    pglob->gl_pathc = 0;
}
