/*
 * opendir/readdir for nx_glob.c and dirs.c: the listing of the folder comes
 * from the IFileMgr at once (zeebo_list, zeebo_file.c).
 */

#include <dirent.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

extern int zeebo_list( const char * path, void ( *add )( const char * name, void * ctx ), void * ctx );

struct DIR
{
    char ** names;
    int count;
    int alloc;
    int next;
    int failed;
    struct dirent entry;
};

static void zeebo_dir_add( const char * name, void * ctx )
{
    DIR * d = ( DIR * ) ctx;
    char ** grown;

    if ( d->failed ) return;
    if ( d->count == d->alloc )
    {
        int alloc = d->alloc ? d->alloc * 2 : 16;
        grown = realloc( d->names, sizeof( *grown ) * ( size_t ) alloc );
        if ( !grown )
        {
            d->failed = 1;
            return;
        }
        d->names = grown;
        d->alloc = alloc;
    }
    d->names[d->count] = strdup( name );
    if ( !d->names[d->count] ) d->failed = 1;
    else d->count++;
}

int closedir( DIR * dirp )
{
    int i;

    if ( !dirp )
    {
        errno = EBADF;
        return -1;
    }
    for ( i = 0; i < dirp->count; i++ ) free( dirp->names[i] );
    free( dirp->names );
    free( dirp );
    return 0;
}

DIR * opendir( const char * name )
{
    DIR * d = calloc( 1, sizeof( *d ) );

    if ( !d )
    {
        errno = ENOMEM;
        return 0;
    }
    if ( zeebo_list( name && *name ? name : ".", zeebo_dir_add, d ) || d->failed )
    {
        errno = d->failed ? ENOMEM : ENOENT;
        closedir( d );
        return 0;
    }
    return d;
}

struct dirent * readdir( DIR * dirp )
{
    if ( !dirp || dirp->next >= dirp->count ) return 0;
    strncpy( dirp->entry.d_name, dirp->names[dirp->next++], NAME_MAX );
    dirp->entry.d_name[NAME_MAX] = '\0';
    return &dirp->entry;
}
