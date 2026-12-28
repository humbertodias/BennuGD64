/*
 * Tell the Web IDE which source line the debugger stopped on.
 * Compiled only into the wasm build.
 */

#include <emscripten.h>

void mod_debug_emscripten_line( const char * file, int line, const char * proc, int id )
{
    if ( line <= 0 )
        return;
    if ( !file )
        file = "";
    if ( !proc )
        proc = "";

    EM_ASM({
        var target = ( typeof parent !== 'undefined' ) ? parent : window;
        target.postMessage({
            type: 'bgdi-debug',
            file: UTF8ToString( $0 ),
            line: $1,
            proc: UTF8ToString( $2 ),
            id: $3
        }, '*');
    }, file, line, proc, id );
}
