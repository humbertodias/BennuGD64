/*
 * newlib declares these POSIX calls and does not ship them for nosys.
 */

#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* getcwd, chdir, mkdir and rmdir are in zeebo_file.c, with the paths. */

char * realpath( const char * path, char * resolved )
{
    if ( !path )
    {
        errno = EINVAL;
        return 0;
    }
    if ( !resolved )
    {
        resolved = malloc( 256 );
        if ( !resolved )
        {
            errno = ENOMEM;
            return 0;
        }
    }
    strncpy( resolved, path, 255 );
    resolved[255] = '\0';
    return resolved;
}
