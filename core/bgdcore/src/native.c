/*
 * Installs the C translation of a program's processes (doc/native.md).
 *
 * A native build links the C that `bgdc --native` wrote and calls
 * bgd_native_install() after loading the DCB; that function hands its table
 * to bgd_native_register(). A translated process replaces the interpreter only
 * if the loaded code is the one it was translated from.
 */

#include <stdio.h>

#include "bgc_program.h"
#include "bgc_proc.h"
#include "offsets.h"

/* FNV-1a over the code words, as bgdc computes it (core/bgdc/src/native_c.c). */
uint32_t bgd_native_code_hash( const int * code, int words )
{
    uint32_t h = 2166136261u ;
    int n ;

    for ( n = 0; n < words; n++ )
    {
        h ^= ( uint32_t ) code[n] ;
        h *= 16777619u ;
    }
    return h ;
}

void bgd_native_register( const BGD_NATIVE_PROC * table, int count )
{
    int n, skipped = 0 ;

    for ( n = 0; n < count; n++ )
    {
        const BGD_NATIVE_PROC * e = &table[n] ;
        PROCDEF * proc = procdef_get( e->index ) ;
        int words = proc ? proc->code_size / ( int ) sizeof( int ) : 0 ;   /* code_size is in bytes */

        if ( !proc || !proc->code || words != e->code_size ||
                bgd_native_code_hash( proc->code, words ) != e->code_hash )
        {
            skipped++ ;
            continue ;
        }
        proc->native = e->func ;
    }

    if ( skipped )
        fprintf( stderr, "bgdi: %d of %d native processes do not match the loaded code; they run interpreted\n", skipped, count ) ;
}

int bgd_native_no_interpreter( INSTANCE * r )
{
    fprintf( stderr, "bgdi: process %s needs the interpreter at %d, which this game is built without; it ends\n",
             r->proc && r->proc->name ? r->proc->name : "?", r->proc && r->code ? ( int )( r->codeptr - r->code ) : -1 ) ;
    LOCDWORD( r, STATUS ) = STATUS_KILLED ;
    return instance_go_leave( r, r->codeptr, LOCDWORD( r, PROCESS_ID ) ) ;
}
