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

#include <stdio.h>
#include "bgd_handles.h"
#include <stdlib.h>
#include <string.h>

#include "bgddl.h"

#include "arrange.h"
#include "files.h"
#include "xstrings.h"
#include "dcb.h"
#include "varspace_file.h"

/* ----------------------------------------------------------------- */

/**
 * @brief Saves a variable to a file, replacing the file.
 * Strings are stored as their length followed by their characters; LOAD and FREAD read the file back.
 * @param filename Path of the file
 * @param data Variable to save, such as a struct or an array
 * @return Size of the data in memory, in bytes (each string counts 4); 0 if the file could not be opened
 */
static int modfile_save( INSTANCE * my, intptr_t * params )
{
    file * fp ;
    const char * filename ;
    int result = 0 ;

    filename = string_get( params[0] ) ;
    if ( !filename ) return 0 ;

    fp = file_open( filename, "wb0" ) ;
    if ( fp )
    {
        result = savetypes( fp, bgd_ptr( params[1] ), bgd_ptr( params[2] ), params[3], 0 );
        file_close( fp ) ;
    }
    string_discard( params[0] ) ;
    return result ;
}

/**
 * @brief Loads into a variable a file written by SAVE or FWRITE.
 * The variable must have the layout of the one that was saved.
 * @param filename Path of the file
 * @param data Variable to fill, such as a struct or an array
 * @return Size of the data in memory, in bytes (each string counts 4); 0 if the file could not be opened
 */
static int modfile_load( INSTANCE * my, intptr_t * params )
{
    file * fp ;
    const char * filename ;
    int result = 0 ;

    filename = string_get( params[0] ) ;
    if ( !filename ) return 0 ;

    fp = file_open( filename, "rb0" ) ;
    if ( fp )
    {
        result = loadtypes( fp, bgd_ptr( params[1] ), bgd_ptr( params[2] ), params[3], 0 );
        file_close( fp ) ;
    }
    string_discard( params[0] ) ;
    return result ;
}

/**
 * @brief Opens a file.
 * If the path does not open, the file is also looked for in a folder named after its extension (such as fpg/ for a .fpg file) and in the search paths.
 * @param filename Path of the file
 * @param mode O_READ to read, O_READWRITE (or O_RDWR) to read and write an existing file, O_WRITE to create or empty it and write, O_ZREAD to read a file that may be gzip-compressed, O_ZWRITE to write it gzip-compressed
 * @return Handle of the open file; 0 if it could not be opened or the mode is not valid
 */
static int modfile_fopen( INSTANCE * my, intptr_t * params )
{
    static char * ops[] = { "rb0", "r+b0", "wb0", "rb", "wb6" } ;
    int r ;

    if ( params[1] < 0 || params[1] > 4 )
    {
        string_discard( params[0] ) ;
        return 0 ;
    }

    r = bgd_handle_put( file_open( string_get( params[0] ), ops[params[1]] ) ) ;
    string_discard( params[0] ) ;
    return r ;
}

/**
 * @brief Closes a file opened with FOPEN.
 * @param handle File handle
 * @return 1; 0 if the handle is not valid
 */
static int modfile_fclose( INSTANCE * my, intptr_t * params )
{
    if ( !bgd_handle_get( params[0] ) ) return 0 ;
    file_close(( file * ) bgd_handle_get( params[0] ) ) ; bgd_handle_free( params[0] ) ;
    return 1 ;
}

/**
 * @brief Reads into a variable data written by FWRITE or SAVE, from the current position of a file.
 * @param handle File handle
 * @param data Variable to fill, such as a struct or an array
 * @return Size of the data in memory, in bytes (each string counts 4); 0 if the handle is not valid
 */
static int modfile_fread( INSTANCE * my, intptr_t * params )
{
    file * fp = ( file * ) bgd_handle_get( params[0] ) ;
    if ( !fp ) return 0 ;
    return loadtypes( fp, bgd_ptr( params[1] ), bgd_ptr( params[2] ), params[3], 0 );
}

/**
 * @brief Writes a variable at the current position of a file.
 * Strings are written as their length followed by their characters; FREAD reads the data back.
 * @param handle File handle
 * @param data Variable to write, such as a struct or an array
 * @return Size of the data in memory, in bytes (each string counts 4); 0 if the handle is not valid
 */
static int modfile_fwrite( INSTANCE * my, intptr_t * params )
{
    file * fp = ( file * ) bgd_handle_get( params[0] ) ;
    if ( !fp ) return 0 ;
    return savetypes( fp, bgd_ptr( params[1] ), bgd_ptr( params[2] ), params[3], 0 );
}

/**
 * @brief Reads bytes from the current position of a file into memory.
 * @param buffer Address of the memory to fill
 * @param length Number of bytes to read
 * @param handle File handle
 * @return Number of bytes read; 0 if the handle is not valid
 */
static int modfile_freadC( INSTANCE * my, intptr_t * params )
{
    file * fp = ( file * ) bgd_handle_get( params[2] ) ;
    if ( !fp ) return 0 ;
    return file_read( fp, bgd_ptr( params[0] ), params[1] );
}

/**
 * @brief Writes bytes from memory at the current position of a file.
 * @param buffer Address of the memory to write
 * @param length Number of bytes to write
 * @param handle File handle
 * @return Number of bytes written; for a file opened with O_ZWRITE, 0 if not all of them were written; 0 if the handle is not valid
 */
static int modfile_fwriteC( INSTANCE * my, intptr_t * params )
{
    file * fp = ( file * ) bgd_handle_get( params[2] ) ;
    if ( !fp ) return 0 ;
    return file_write( fp, bgd_ptr( params[0] ), params[1] );
}

/**
 * @brief Moves the read and write position of a file.
 * @param handle File handle
 * @param offset Position in bytes, counted from the point that origin sets
 * @param origin SEEK_SET from the start, SEEK_CUR from the current position, SEEK_END from the end
 * @return 0 on success, -1 on failure or if the handle is not valid; for a file opened with O_ZREAD or O_ZWRITE, the new position or -1
 */
static int modfile_fseek( INSTANCE * my, intptr_t * params )
{
    file * fp = ( file * ) bgd_handle_get( params[0] ) ;
    if ( !fp ) return -1 ;
    return file_seek( fp, params[1], params[2] ) ;
}

/**
 * @brief Moves the position of a file back to its start.
 * Does nothing if the handle is not valid.
 * @param handle File handle
 */
static int modfile_frewind( INSTANCE * my, intptr_t * params )
{
    file * fp = ( file * ) bgd_handle_get( params[0] ) ;
    if ( fp ) file_rewind( fp ) ;
    return 1;
}

/**
 * @brief The current read and write position of a file.
 * @param handle File handle
 * @return Position, in bytes from the start of the file; -1 if the handle is not valid
 */
static int modfile_ftell( INSTANCE * my, intptr_t * params )
{
    file * fp = ( file * ) bgd_handle_get( params[0] ) ;
    if ( !fp ) return -1 ;
    return file_pos( fp ) ;
}

/**
 * @brief Writes out the data of a file still held in memory.
 * @param handle File handle
 * @return 0 on success, -1 on failure or if the handle is not valid; always 0 for a file opened with O_ZREAD or O_ZWRITE
 */
static int modfile_fflush( INSTANCE * my, intptr_t * params )
{
    file * fp = ( file * ) bgd_handle_get( params[0] ) ;
    if ( !fp ) return -1 ;
    return file_flush( fp ) ;
}

/**
 * @brief The size of an open file.
 * @param handle File handle
 * @return Size in bytes; for a file opened with O_ZREAD, the uncompressed size; -1 if the handle is not valid
 */
static int modfile_filelength( INSTANCE * my, intptr_t * params )
{
    file * fp = ( file * ) bgd_handle_get( params[0] ) ;
    if ( !fp ) return -1 ;
    return file_size( fp ) ;
}

/**
 * @brief Writes a line of text at the current position of a file.
 * Adds a carriage return and a line feed unless the text ends with a line feed.
 * @param handle File handle
 * @param text Text to write
 * @return Number of bytes of the text written, without the line end added; 0 if the handle is not valid
 */
static int modfile_fputs( INSTANCE * my, intptr_t * params )
{
    char * str = ( char * ) string_get( params[1] );
    file * fp = ( file * ) bgd_handle_get( params[0] ) ;
    int r = 0 ;

    if ( !fp || !str )
    {
        string_discard( params[1] ) ;
        return 0 ;
    }
    r = file_puts( fp, str ) ;
    if ( !*str || str[strlen( str )-1] != '\n' ) file_puts( fp, "\r\n" ) ;
    /*    int r = file_puts ((file *)params[0], string_get(params[1])) ; */
    string_discard( params[1] ) ;
    return r ;
}

/**
 * @brief Reads a line of text from the current position of a file.
 * @param handle File handle
 * @return The line, without its line end; an empty string at the end of the file or if the handle is not valid
 */
static int modfile_fgets( INSTANCE * my, intptr_t * params )
{
    char buffer[1025] ;
    int len, done = 0 ;
    int str = string_new( "" );
    file * fp = ( file * ) bgd_handle_get( params[0] ) ;

    while ( fp && !done )
    {
        len = file_gets( fp, buffer, sizeof( buffer ) - 1) ;
        if ( len < 1 ) break;

        if ( buffer[len-1] == '\r' || buffer[len-1] == '\n' )
        {
            len--;
            if ( len && ( buffer[len-1] == '\r' || buffer[len-1] == '\n' )) len--;
            buffer[len] = '\0' ;
            done = 1;
        }
        string_concat( str, buffer );
    }
    string_use( str ) ;
    return str ;
}

/**
 * @brief The content of a file, as a string.
 * Reading stops at the first zero byte; a gzip-compressed file is decompressed.
 * @param filename Path of the file
 * @return The content; an empty string if the file could not be opened
 */
static int modfile_file( INSTANCE * my, intptr_t * params )
{
    char buffer[1025] ;
    int str = string_new( "" ) ;
    file * f ;
    int l;

    f = file_open( string_get( params[0] ), "rb" ) ;
    string_discard( params[0] ) ;

    if ( f )
    {
        while ( !file_eof( f ) )
        {
            l = file_read( f, buffer, sizeof( buffer ) - 1 ) ;
            buffer[l] = '\0' ;
            if ( l )
            {
                string_concat( str, buffer ) ;
                buffer[0] = '\0' ;
            }
            else
                break;
        }
        file_close( f ) ;
    }

    string_use( str ) ;

    return str ;
}

/**
 * @brief Tells whether a read has reached the end of a file.
 * @param handle File handle
 * @return 1 once a read has hit the end of the file or if the handle is not valid, 0 otherwise
 */
static int modfile_feof( INSTANCE * my, intptr_t * params )
{
    file * fp = ( file * ) bgd_handle_get( params[0] ) ;
    if ( !fp ) return 1 ;
    return file_eof( fp ) ;
}

/**
 * @brief Tells whether a file can be opened for reading.
 * The file is looked for as FOPEN does.
 * @param filename Path of the file
 * @return 1 if it exists, 0 if not
 */
static int modfile_exists( INSTANCE * my, intptr_t * params )
{
    int r = file_exists( string_get( params[0] ) ) ;
    string_discard( params[0] ) ;
    return r ;
}

/**
 * @brief Deletes a file.
 * @param filename Path of the file
 * @return 0 on success, -1 on failure
 */
static int modfile_remove( INSTANCE * my, intptr_t * params )
{
    int r = file_remove( string_get( params[0] ) ) ;
    string_discard( params[0] ) ;
    return r ;
}

/**
 * @brief Renames or moves a file.
 * @param source Current path of the file
 * @param target New path
 * @return 0 on success, non-zero on failure
 */
static int modfile_move( INSTANCE * my, intptr_t * params )
{
    int r = file_move( string_get( params[0] ), string_get( params[1] ) ) ;
    string_discard( params[1] ) ;
    string_discard( params[0] ) ;
    return r ;
}

/* ----------------------------------------------------------------- */
/* exports                                                           */
/* ----------------------------------------------------------------- */

#include "mod_file_exports.h"

/* ----------------------------------------------------------------- */
