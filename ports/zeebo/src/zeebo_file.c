/*
 * newlib syscalls for the Zeebo module.
 *
 * nosys fopen fails, and that made main() return -1 from AEEMod_Load before
 * the emulator had an applet. Zeebx serves the module directory through
 * IFileMgr, so open/read/seek go there once AEEMod_Load has stored the shell.
 *
 * The other file calls go there too: remove, rename, mkdir, rmdir, stat and
 * the folder listing (zeebo_dirent.c). The IFileMgr slots are the ones the
 * zeebx-core crate lists (brew/aee_slots.rs, from the firmware's vtables),
 * and FileInfo is laid out as zeebx writes it; no console has run them.
 *
 * Paths: BREW opens them relative to the module's folder. bgdi's current
 * folder is kept here: "/" is the module's folder, a relative path is joined
 * to the current folder, "." and ".." are resolved, and the path BREW gets is
 * relative ("sub/file"). A path with ':' (fs:/...) goes as it is.
 */

#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define AEECLSID_FILEMGR 0x01001003u
#define OFM_READWRITE    0x0002u
#define OFM_CREATE       0x0004u
#define OFM_APPEND       0x0008u
#define ZEEBO_FD_MAX     16

typedef int ( *zeebo_create_fn )( void * shell, uint32_t clsid, void ** out );
typedef void * ( *zeebo_open_fn )( void * fm, const char * path, uint32_t mode );
typedef uint32_t ( *zeebo_rw_fn )( void * file, void * buf, uint32_t count );
typedef int ( *zeebo_seek_fn )( void * file, uint32_t whence, int pos );
typedef int ( *zeebo_info_fn )( void * file, void * info );
typedef int ( *zeebo_release_fn )( void * obj );
typedef int ( *zeebo_path_fn )( void * fm, const char * path );
typedef int ( *zeebo_path2_fn )( void * fm, const char * from, const char * to );
typedef int ( *zeebo_getinfo_fn )( void * fm, const char * path, void * info );
typedef int ( *zeebo_enuminit_fn )( void * fm, const char * dir, int dirs );
typedef int ( *zeebo_enumnext_fn )( void * fm, void * info );

/* IFileMgr slots. */
#define ZEEBO_FM_OPENFILE   2
#define ZEEBO_FM_GETINFO    3
#define ZEEBO_FM_REMOVE     4
#define ZEEBO_FM_MKDIR      5
#define ZEEBO_FM_RMDIR      6
#define ZEEBO_FM_ENUMINIT   10
#define ZEEBO_FM_ENUMNEXT   11
#define ZEEBO_FM_RENAME     12

#define ZEEBO_SUCCESS       0
#define ZEEBO_FA_DIR        0x02u
#define ZEEBO_PATH_MAX      256

typedef struct
{
    void * file;
    int pos;
    int size;
} zeebo_fd;

static void * zeebo_shell;
static void * zeebo_fm;
static zeebo_fd zeebo_fds[ZEEBO_FD_MAX];
static char zeebo_cwd[ZEEBO_PATH_MAX] = "/";

void zeebo_set_shell( void * shell )
{
    zeebo_shell = shell;
}

void * zeebo_get_shell( void )
{
    return zeebo_shell;
}

static void ** zeebo_vt( void * obj )
{
    return *( void *** )obj;
}

static void * zeebo_filemgr( void )
{
    zeebo_create_fn create;
    void * out;

    if ( zeebo_fm || !zeebo_shell ) return zeebo_fm;
    create = ( zeebo_create_fn )( uintptr_t )zeebo_vt( zeebo_shell )[2];
    out = 0;
    if ( create( zeebo_shell, AEECLSID_FILEMGR, &out ) == 0 ) zeebo_fm = out;
    return zeebo_fm;
}

static int zeebo_alloc_fd( void )
{
    int i;

    for ( i = 0; i < ZEEBO_FD_MAX; i++ )
        if ( !zeebo_fds[i].file ) return i;
    return -1;
}

static void zeebo_putc( char c )
{
    unsigned int op = 3;
    unsigned int arg = ( unsigned int )( uintptr_t )&c;

    __asm__ volatile (
        "mov r0, %0\n"
        "mov r1, %1\n"
        "svc #0xab\n"
        :
        : "r"( op ), "r"( arg )
        : "r0", "r1", "lr", "memory"
    );
}

/* The path BREW gets for path: see the top of this file. 0 if it is too long. */
int zeebo_path( const char * path, char * out, size_t size )
{
    char joined[ZEEBO_PATH_MAX * 2];
    const char * p, * end;
    size_t len = 0, n;

    if ( strchr( path, ':' ) )
    {
        if ( strlen( path ) >= size ) return 0;
        strcpy( out, path );
        return 1;
    }
    if ( path[0] == '/' ) snprintf( joined, sizeof( joined ), "%s", path );
    else snprintf( joined, sizeof( joined ), "%s/%s", zeebo_cwd, path );

    out[0] = '\0';
    for ( p = joined; *p; p = end )
    {
        while ( *p == '/' ) p++;
        for ( end = p; *end && *end != '/'; end++ ) ;
        n = ( size_t )( end - p );
        if ( !n || ( n == 1 && p[0] == '.' ) ) continue;
        if ( n == 2 && p[0] == '.' && p[1] == '.' )
        {
            while ( len > 0 && out[len - 1] != '/' ) len--;
            if ( len > 0 ) len--;
            out[len] = '\0';
            continue;
        }
        if ( len + ( len ? 1 : 0 ) + n >= size ) return 0;
        if ( len ) out[len++] = '/';
        memcpy( out + len, p, n );
        len += n;
        out[len] = '\0';
    }
    return 1;
}

/* FileInfo as zeebx writes it: attributes, date, size, then the name (the
 * path, as asked), 64 bytes. */
typedef struct
{
    uint32_t attrib;
    uint32_t date;
    uint32_t size;
    char name[64];
} zeebo_file_info;

/* IFileMgr GetInfo of path (already BREW's): 0 when it exists. */
static int zeebo_info( const char * brew, zeebo_file_info * info )
{
    void * fm = zeebo_filemgr();

    memset( info, 0, sizeof( *info ) );
    if ( !fm ) return -1;
    if ( !brew[0] )     /* the module's folder */
    {
        info->attrib = ZEEBO_FA_DIR;
        return 0;
    }
    return ( ( zeebo_getinfo_fn )( uintptr_t )zeebo_vt( fm )[ZEEBO_FM_GETINFO] )( fm, brew, info ) == ZEEBO_SUCCESS ? 0 : -1;
}

/* A call of the IFileMgr with one path: Remove, MkDir, RmDir. */
static int zeebo_path_call( int method, const char * path )
{
    char brew[ZEEBO_PATH_MAX];
    void * fm = zeebo_filemgr();

    if ( !path || !zeebo_path( path, brew, sizeof( brew ) ) || !brew[0] )
    {
        errno = ENOENT;
        return -1;
    }
    if ( !fm )
    {
        errno = ENOSYS;
        return -1;
    }
    if ( ( ( zeebo_path_fn )( uintptr_t )zeebo_vt( fm )[method] )( fm, brew ) != ZEEBO_SUCCESS )
    {
        errno = EACCES;
        return -1;
    }
    return 0;
}

int _unlink( const char * path )
{
    return zeebo_path_call( ZEEBO_FM_REMOVE, path );
}

int mkdir( const char * path, mode_t mode )
{
    ( void ) mode;
    return zeebo_path_call( ZEEBO_FM_MKDIR, path );
}

int rmdir( const char * path )
{
    return zeebo_path_call( ZEEBO_FM_RMDIR, path );
}

/* newlib's rename links and unlinks; BREW renames. */
int rename( const char * from, const char * to )
{
    char brew_from[ZEEBO_PATH_MAX], brew_to[ZEEBO_PATH_MAX];
    void * fm = zeebo_filemgr();

    if ( !from || !to || !zeebo_path( from, brew_from, sizeof( brew_from ) ) ||
         !zeebo_path( to, brew_to, sizeof( brew_to ) ) || !brew_from[0] || !brew_to[0] )
    {
        errno = ENOENT;
        return -1;
    }
    if ( !fm )
    {
        errno = ENOSYS;
        return -1;
    }
    if ( ( ( zeebo_path2_fn )( uintptr_t )zeebo_vt( fm )[ZEEBO_FM_RENAME] )( fm, brew_from, brew_to ) != ZEEBO_SUCCESS )
    {
        errno = EACCES;
        return -1;
    }
    return 0;
}

int _stat( const char * path, struct stat * st )
{
    char brew[ZEEBO_PATH_MAX];
    zeebo_file_info info;

    if ( !path || !st || !zeebo_path( path, brew, sizeof( brew ) ) || zeebo_info( brew, &info ) )
    {
        errno = ENOENT;
        return -1;
    }
    memset( st, 0, sizeof( *st ) );
    if ( info.attrib & ZEEBO_FA_DIR ) st->st_mode = S_IFDIR | 0755;
    else
    {
        st->st_mode = S_IFREG | 0644;
        st->st_size = ( off_t )info.size;
    }
    return 0;
}

char * getcwd( char * buf, size_t size )
{
    size_t n = strlen( zeebo_cwd ) + 1;

    if ( !buf )
    {
        if ( size < n ) size = n;
        buf = malloc( size );
        if ( !buf )
        {
            errno = ENOMEM;
            return 0;
        }
    }
    else if ( size < n )
    {
        errno = ERANGE;
        return 0;
    }
    memcpy( buf, zeebo_cwd, n );
    return buf;
}

int chdir( const char * path )
{
    char brew[ZEEBO_PATH_MAX];
    zeebo_file_info info;

    if ( !path || !*path || strchr( path, ':' ) || !zeebo_path( path, brew, sizeof( brew ) - 1 ) )
    {
        errno = ENOENT;
        return -1;
    }
    if ( zeebo_info( brew, &info ) || !( info.attrib & ZEEBO_FA_DIR ) )
    {
        errno = ENOTDIR;
        return -1;
    }
    snprintf( zeebo_cwd, sizeof( zeebo_cwd ), "/%s", brew );
    return 0;
}

/* The names in folder path (BREW's EnumInit/EnumNext): the folders, then the
 * files, each as its last component. Calls add( name, ctx ) for each; -1 if
 * the folder can't be listed. For zeebo_dirent.c. */
int zeebo_list( const char * path, void ( *add )( const char * name, void * ctx ), void * ctx )
{
    char brew[ZEEBO_PATH_MAX];
    zeebo_file_info info;
    void * fm = zeebo_filemgr();
    int dirs;
    const char * name;

    if ( !path || !zeebo_path( path, brew, sizeof( brew ) ) || !fm ) return -1;
    if ( zeebo_info( brew, &info ) || !( info.attrib & ZEEBO_FA_DIR ) ) return -1;
    for ( dirs = 1; dirs >= 0; dirs-- )
    {
        if ( ( ( zeebo_enuminit_fn )( uintptr_t )zeebo_vt( fm )[ZEEBO_FM_ENUMINIT] )( fm, brew, dirs ) != ZEEBO_SUCCESS ) continue;
        while ( ( ( zeebo_enumnext_fn )( uintptr_t )zeebo_vt( fm )[ZEEBO_FM_ENUMNEXT] )( fm, &info ) )
        {
            info.name[sizeof( info.name ) - 1] = '\0';
            name = strrchr( info.name, '/' );
            name = name ? name + 1 : info.name;
            if ( *name ) add( name, ctx );
        }
    }
    return 0;
}

int _open( const char * path, int flags, int mode )
{
    char brew[ZEEBO_PATH_MAX];
    void * fm;
    zeebo_open_fn open_file;
    zeebo_info_fn info;
    void * file;
    unsigned char raw[16];
    uint32_t size;
    uint32_t brew_mode = 0;
    int slot;
    int acc;

    ( void )mode;
    if ( !path || !path[0] || !zeebo_path( path, brew, sizeof( brew ) ) || !brew[0] )
    {
        errno = ENOENT;
        return -1;
    }
    fm = zeebo_filemgr();
    if ( !fm )
    {
        errno = ENOENT;
        return -1;
    }

    acc = flags & O_ACCMODE;
    if ( acc != O_RDONLY ) brew_mode |= OFM_READWRITE;
    if ( flags & O_CREAT ) brew_mode |= OFM_CREATE;
    if ( flags & O_APPEND ) brew_mode |= OFM_APPEND;

    slot = zeebo_alloc_fd();
    if ( slot < 0 )
    {
        errno = EMFILE;
        return -1;
    }

    open_file = ( zeebo_open_fn )( uintptr_t )zeebo_vt( fm )[ZEEBO_FM_OPENFILE];
    file = open_file( fm, brew, brew_mode );
    if ( !file )
    {
        errno = ENOENT;
        return -1;
    }

    memset( raw, 0, sizeof( raw ) );
    info = ( zeebo_info_fn )( uintptr_t )zeebo_vt( file )[9];
    info( file, raw );
    memcpy( &size, raw + 12, sizeof( size ) );

    zeebo_fds[slot].file = file;
    zeebo_fds[slot].pos = 0;
    zeebo_fds[slot].size = ( int )size;
    return slot + 3;
}

int _close( int fd )
{
    zeebo_release_fn release;
    int slot = fd - 3;

    if ( slot < 0 || slot >= ZEEBO_FD_MAX || !zeebo_fds[slot].file )
    {
        errno = EBADF;
        return -1;
    }
    release = ( zeebo_release_fn )( uintptr_t )zeebo_vt( zeebo_fds[slot].file )[1];
    release( zeebo_fds[slot].file );
    zeebo_fds[slot].file = 0;
    return 0;
}

int _read( int fd, char * buf, int len )
{
    zeebo_rw_fn read_file;
    uint32_t got;
    int slot = fd - 3;

    if ( slot < 0 || slot >= ZEEBO_FD_MAX || !zeebo_fds[slot].file || !buf || len < 0 )
    {
        errno = EBADF;
        return -1;
    }
    if ( len == 0 ) return 0;
    read_file = ( zeebo_rw_fn )( uintptr_t )zeebo_vt( zeebo_fds[slot].file )[3];
    got = read_file( zeebo_fds[slot].file, buf, ( uint32_t )len );
    zeebo_fds[slot].pos += ( int )got;
    return ( int )got;
}

int _write( int fd, const char * buf, int len )
{
    zeebo_rw_fn write_file;
    int i;
    int slot = fd - 3;

    if ( fd == 1 || fd == 2 )
    {
        if ( !buf || len < 0 ) return -1;
        for ( i = 0; i < len; i++ ) zeebo_putc( buf[i] );
        return len;
    }
    if ( slot < 0 || slot >= ZEEBO_FD_MAX || !zeebo_fds[slot].file || !buf || len < 0 )
    {
        errno = EBADF;
        return -1;
    }
    write_file = ( zeebo_rw_fn )( uintptr_t )zeebo_vt( zeebo_fds[slot].file )[5];
    return ( int )write_file( zeebo_fds[slot].file, ( void * )buf, ( uint32_t )len );
}

int _lseek( int fd, int ptr, int dir )
{
    zeebo_seek_fn seek;
    int slot = fd - 3;
    int next;

    if ( slot < 0 || slot >= ZEEBO_FD_MAX || !zeebo_fds[slot].file )
    {
        errno = EBADF;
        return -1;
    }
    if ( dir == SEEK_SET ) next = ptr;
    else if ( dir == SEEK_CUR ) next = zeebo_fds[slot].pos + ptr;
    else if ( dir == SEEK_END ) next = zeebo_fds[slot].size + ptr;
    else
    {
        errno = EINVAL;
        return -1;
    }
    if ( next < 0 ) next = 0;
    seek = ( zeebo_seek_fn )( uintptr_t )zeebo_vt( zeebo_fds[slot].file )[7];
    seek( zeebo_fds[slot].file, 0, next );
    zeebo_fds[slot].pos = next;
    return next;
}

int _fstat( int fd, struct stat * st )
{
    int slot = fd - 3;

    if ( !st )
    {
        errno = EFAULT;
        return -1;
    }
    memset( st, 0, sizeof( *st ) );
    if ( fd >= 0 && fd < 3 )
    {
        st->st_mode = S_IFCHR;
        return 0;
    }
    if ( slot < 0 || slot >= ZEEBO_FD_MAX || !zeebo_fds[slot].file )
    {
        errno = EBADF;
        return -1;
    }
    st->st_mode = S_IFREG | 0644;
    st->st_size = zeebo_fds[slot].size;
    return 0;
}

int _isatty( int fd )
{
    return fd >= 0 && fd < 3;
}

/* nosys grows the heap from `end`, inside the module. Zeebx only maps 1 MB
 * past that image, and the interpreter asks for 256 KB blocks. newlib uses
 * the 64 MB Zeebx maps at 0x14000000, just after the BREW heap, so a title
 * screen that fills 16 MB does not make the next malloc write to address 0. */
#define ZEEBO_SBRK_BASE 0x14000000u
#define ZEEBO_SBRK_END  0x18000000u

void * _sbrk( int incr )
{
    static unsigned char * brk = ( unsigned char * )ZEEBO_SBRK_BASE;
    unsigned char * prev = brk;

    if ( incr < 0 || ( uintptr_t )( brk + incr ) > ZEEBO_SBRK_END )
    {
        errno = ENOMEM;
        return ( void * )-1;
    }
    brk += incr;
    return prev;
}
