/*
 *  Symbol report for editors (bgdc --symbols <file>).
 *
 *  The compiler calls these hooks where it declares something. The report is a
 *  JSON file that bgdc-lsp and the web IDE (ports/wasm/ide) read:
 *
 *    { "version": 1, "complete": true,
 *      "files":       [ { "name": "game.prg", "path": "/abs/game.prg" } ],
 *      "includes":    [ { "file": 0, "line": 3, "target": 1 } ],
 *      "modules":     [ "libgrbase", "mod_video" ],
 *      "diagnostics": [ { "severity": "error", "file": 0, "line": 9,
 *                         "message": "...", "token": "FOO" } ],
 *      "symbols":     [ { "name": "SPEED", "kind": "global", "type": "int",
 *                         "file": 0, "line": 5 } ],
 *      "available":   [ { "name": "RAND", "kind": "sysproc", "type": "int",
 *                         "signature": "RAND(int, int)", "module": "mod_rand" } ] }
 *
 *  A "scope" record follows a process, function or the main BEGIN block once
 *  its END is read, with the lines of both ends ("line" and "end").
 *
 *  "modules" lists the modules built into a static bgdc, which import can
 *  name; a shared bgdc leaves it empty. "available" holds the functions and
 *  constants of the mod_* modules among them that the program does not
 *  import, each with its "module", for auto-import. "file" indexes "files"; -1 means the symbol comes from a module, named by
 *  "module". Lines start at 1. Names are in upper case, as the compiler keeps
 *  them. The report is written at the end, or by compile_error with
 *  "complete": false and the symbols declared up to the error.
 */

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bgdc.h"


#define SYSPROCS_ONLY_DECLARE
#include "sysprocs.h"

#ifdef _WIN32
#define strcasecmp _stricmp
#endif

int symbols_enabled = 0 ;

typedef struct
{
    char * data ;
    size_t len ;
    size_t cap ;
    int    count ;
}
sbuf ;

static char * output_path = NULL ;
static sbuf   symbols_json ;
static sbuf   diagnostics_json ;
static sbuf   includes_json ;
static sbuf   modules_json ;
static sbuf   available_json ;

#define MAX_IMPORTED 256
static const char * imported[MAX_IMPORTED] ;
static int          n_imported = 0 ;
static int    written = 0 ;

static char * overlay_path[MAX_SOURCES] ;
static char * overlay_source[MAX_SOURCES] ;
static int    overlay_count = 0 ;

static char * resolved[MAX_SOURCES] ;

static const char * current_module = NULL ;
static int          containers[64] ;
static int          container_depth = 0 ;

extern PROCDEF ** procs ;
extern char *     possible_paths[] ;

/* ---------------------------------------------------------------------- */

static void sb_append( sbuf * b, const char * s, size_t n )
{
    if ( b->len + n + 1 > b->cap )
    {
        size_t cap = b->cap ? b->cap : 4096 ;
        while ( b->len + n + 1 > cap ) cap *= 2 ;
        b->data = ( char * ) realloc( b->data, cap ) ;
        if ( !b->data )
        {
            fprintf( stdout, "symbols: out of memory\n" ) ;
            exit( 1 ) ;
        }
        b->cap = cap ;
    }
    memcpy( b->data + b->len, s, n ) ;
    b->len += n ;
    b->data[b->len] = 0 ;
}

static void sb_puts( sbuf * b, const char * s )
{
    sb_append( b, s, strlen( s ) ) ;
}

static void sb_printf( sbuf * b, const char * fmt, ... )
{
    char text[1024] ;
    va_list ap ;
    va_start( ap, fmt ) ;
    vsnprintf( text, sizeof( text ), fmt, ap ) ;
    va_end( ap ) ;
    sb_puts( b, text ) ;
}

/* A JSON string, or null. Bytes above 0x7F pass through unchanged. */
static void sb_string( sbuf * b, const char * s )
{
    const unsigned char * p ;
    char esc[8] ;

    if ( !s )
    {
        sb_puts( b, "null" ) ;
        return ;
    }
    sb_puts( b, "\"" ) ;
    for ( p = ( const unsigned char * ) s ; *p ; p++ )
    {
        switch ( *p )
        {
            case '"':  sb_puts( b, "\\\"" ) ; break ;
            case '\\': sb_puts( b, "\\\\" ) ; break ;
            case '\n': sb_puts( b, "\\n" ) ; break ;
            case '\r': sb_puts( b, "\\r" ) ; break ;
            case '\t': sb_puts( b, "\\t" ) ; break ;
            default:
                if ( *p < 0x20 )
                {
                    snprintf( esc, sizeof( esc ), "\\u%04x", *p ) ;
                    sb_puts( b, esc ) ;
                }
                else sb_append( b, ( const char * ) p, 1 ) ;
        }
    }
    sb_puts( b, "\"" ) ;
}

/* Starts an object in an array and writes its first field. */
static void sb_begin( sbuf * b, const char * field, const char * value )
{
    if ( b->count++ ) sb_puts( b, ",\n" ) ;
    sb_printf( b, "{\"%s\":", field ) ;
    sb_string( b, value ) ;
}

static void sb_field( sbuf * b, const char * field, const char * value )
{
    if ( !value ) return ;
    sb_printf( b, ",\"%s\":", field ) ;
    sb_string( b, value ) ;
}

static void sb_location( sbuf * b, int file, int line )
{
    sb_printf( b, ",\"file\":%d,\"line\":%d", file, file < 0 ? 0 : line ) ;
    if ( file < 0 ) sb_field( b, "module", current_module ? current_module : "core" ) ;
}

/* ---------------------------------------------------------------------- */

/* A type as it is declared: int, string[10], point pointer. */
static void describe_type( char * buffer, size_t size, TYPEDEF t )
{
    char inner[256] ;
    const char * name = NULL ;

    switch ( t.chunk[0].type )
    {
        case TYPE_INT:    name = "int" ; break ;
        case TYPE_DWORD:  name = "dword" ; break ;
        case TYPE_SHORT:  name = "short" ; break ;
        case TYPE_WORD:   name = "word" ; break ;
        case TYPE_BYTE:   name = "byte" ; break ;
        case TYPE_SBYTE:  name = "signed byte" ; break ;
        case TYPE_CHAR:   name = "char" ; break ;
        case TYPE_FLOAT:  name = "float" ; break ;
        case TYPE_STRING: name = "string" ; break ;
        case TYPE_STRUCT:
        {
            int code = typedef_name_of( t ) ;
            name = code ? identifier_name( code ) : "struct" ;
            break ;
        }
        case TYPE_ARRAY:
            describe_type( inner, sizeof( inner ), typedef_reduce( t ) ) ;
            snprintf( buffer, size, "%.240s[%d]", inner, t.chunk[0].count ) ;
            return ;
        case TYPE_POINTER:
            describe_type( inner, sizeof( inner ), typedef_reduce( t ) ) ;
            snprintf( buffer, size, "%.240s pointer", inner ) ;
            return ;
        default:
            name = "undefined" ;
    }
    snprintf( buffer, size, "%s", name ) ;
}

static const char * basic_type( int type )
{
    static char buffer[64] ;
    describe_type( buffer, sizeof( buffer ), typedef_new( ( BASETYPE ) type ) ) ;
    return buffer ;
}

/* ---------------------------------------------------------------------- */

static char * resolve_path( const char * requested )
{
    char here[__MAX_PATH] ;
    const char * name = requested, * p ;
    FILE * f ;
    int i ;

    if (( f = fopen( requested, "rb" ) ) )
    {
        fclose( f ) ;
        return getfullpath( ( char * ) requested ) ;
    }

    for ( p = requested ; *p ; p++ ) if ( *p == '/' || *p == '\\' ) name = p + 1 ;
    for ( i = 0 ; possible_paths[i] ; i++ )
    {
        snprintf( here, sizeof( here ), "%s%s", possible_paths[i], name ) ;
        if (( f = fopen( here, "rb" ) ) )
        {
            fclose( f ) ;
            return getfullpath( here ) ;
        }
    }
    return getfullpath( ( char * ) requested ) ;
}

static int same_path( const char * a, const char * b )
{
    for ( ; *a && *b ; a++, b++ )
    {
        char ca = *a == '\\' ? '/' : *a, cb = *b == '\\' ? '/' : *b ;
#ifdef _WIN32
        ca = TOUPPER( ca ) ; cb = TOUPPER( cb ) ;
#endif
        if ( ca != cb ) return 0 ;
    }
    return *a == *b ;
}

void symbols_set_output( const char * path )
{
    int i ;

    symbols_enabled = 1 ;
    output_path = strdup( path ) ;

    /* Compiler built-ins; modules add theirs through sysproc_add. */
    for ( i = 0 ; sysprocs[i].name ; i++ )
        symbols_sysproc( sysprocs[i].name, sysprocs[i].paramtypes, sysprocs[i].type ) ;
}

/* The editor's unsaved text for path, read from source instead. */
void symbols_add_overlay( const char * path, const char * source )
{
    if ( overlay_count == MAX_SOURCES ) return ;
    overlay_path[overlay_count] = getfullpath( ( char * ) path ) ;
    overlay_source[overlay_count] = strdup( source ) ;
    overlay_count++ ;
}

/* Records where file came from, and returns the overlay to read instead, if any. */
const char * symbols_source_for( const char * requested, int file )
{
    int i ;

    if ( !symbols_enabled || file < 0 || file >= MAX_SOURCES ) return NULL ;
    resolved[file] = resolve_path( requested ) ;
    if ( !resolved[file] ) return NULL ;
    for ( i = 0 ; i < overlay_count ; i++ )
        if ( overlay_path[i] && same_path( overlay_path[i], resolved[file] ) ) return overlay_source[i] ;
    return NULL ;
}

/* ---------------------------------------------------------------------- */

void symbols_set_module( const char * name )
{
    int i ;

    current_module = name ;
    if ( !name ) return ;
    for ( i = 0 ; i < n_imported ; i++ ) if ( !strcmp( imported[i], name ) ) return ;
    if ( n_imported < MAX_IMPORTED ) imported[n_imported++] = name ;
}

int symbols_module_imported( const char * name )
{
    int i ;
    for ( i = 0 ; i < n_imported ; i++ ) if ( !strcmp( imported[i], name ) ) return 1 ;
    return 0 ;
}

const char * symbols_get_module( void )
{
    return current_module ;
}

void symbols_push_container( int code )
{
    if ( container_depth < ( int )( sizeof( containers ) / sizeof( containers[0] ) ) )
        containers[container_depth] = code ;
    container_depth++ ;
}

void symbols_pop_container( void )
{
    if ( container_depth > 0 ) container_depth-- ;
}

/* ---------------------------------------------------------------------- */

void symbols_variable( VARSPACE * n, int code, int file, int line, TYPEDEF type )
{
    char typetext[256] ;
    const char * kind = "variable", * container = NULL ;
    int i ;

    if ( !symbols_enabled || code < 0 ) return ;

    if ( n == &global ) kind = "global" ;
    else if ( n == &local ) kind = "local" ;
    else
    {
        for ( i = 0 ; i < procdef_count ; i++ )
        {
            if ( !procs[i] ) continue ;
            if ( procs[i]->privars == n ) kind = "private" ;
            else if ( procs[i]->pubvars == n ) kind = "public" ;
            else continue ;
            container = identifier_name( procs[i]->identifier ) ;
            break ;
        }
        if ( !container && container_depth > 0 && container_depth <= 64 )
        {
            kind = "member" ;
            container = identifier_name( containers[container_depth - 1] ) ;
        }
    }

    describe_type( typetext, sizeof( typetext ), type ) ;
    sb_begin( &symbols_json, "name", identifier_name( code ) ) ;
    sb_field( &symbols_json, "kind", kind ) ;
    sb_field( &symbols_json, "type", typetext ) ;
    sb_field( &symbols_json, "container", container ) ;
    sb_location( &symbols_json, file, line ) ;
    sb_puts( &symbols_json, "}" ) ;
}

void symbols_param( PROCDEF * proc, int code, int file, int line, TYPEDEF type )
{
    char typetext[256] ;

    if ( !symbols_enabled ) return ;
    describe_type( typetext, sizeof( typetext ), type ) ;
    sb_begin( &symbols_json, "name", identifier_name( code ) ) ;
    sb_field( &symbols_json, "kind", "param" ) ;
    sb_field( &symbols_json, "type", typetext ) ;
    sb_field( &symbols_json, "container", identifier_name( proc->identifier ) ) ;
    sb_location( &symbols_json, file, line ) ;
    sb_puts( &symbols_json, "}" ) ;
}

void symbols_constant( int code, int file, int line, TYPEDEF type, int value )
{
    char typetext[256], valuetext[64] ;

    if ( !symbols_enabled ) return ;
    describe_type( typetext, sizeof( typetext ), type ) ;
    sb_begin( &symbols_json, "name", identifier_name( code ) ) ;
    sb_field( &symbols_json, "kind", "const" ) ;
    sb_field( &symbols_json, "type", typetext ) ;
    if ( typedef_is_string( type ) ) sb_field( &symbols_json, "value", string_get( value ) ) ;
    else
    {
        if ( typedef_is_float( type ) )
        {
            float f ;
            memcpy( &f, &value, sizeof( f ) ) ;
            snprintf( valuetext, sizeof( valuetext ), "%g", f ) ;
        }
        else snprintf( valuetext, sizeof( valuetext ), "%d", value ) ;
        sb_field( &symbols_json, "value", valuetext ) ;
    }
    sb_location( &symbols_json, file, line ) ;
    sb_puts( &symbols_json, "}" ) ;
}

void symbols_type( int code, int file, int line )
{
    if ( !symbols_enabled ) return ;
    sb_begin( &symbols_json, "name", identifier_name( code ) ) ;
    sb_field( &symbols_json, "kind", "type" ) ;
    sb_location( &symbols_json, file, line ) ;
    sb_puts( &symbols_json, "}" ) ;
}

void symbols_process( PROCDEF * proc, int file, int line, const char * signature, int defined )
{
    if ( !symbols_enabled ) return ;
    sb_begin( &symbols_json, "name", identifier_name( proc->identifier ) ) ;
    sb_field( &symbols_json, "kind", ( proc->flags & PROC_FUNCTION ) ? "function" : "process" ) ;
    sb_field( &symbols_json, "type", basic_type( proc->type ) ) ;
    sb_field( &symbols_json, "signature", signature ) ;
    sb_printf( &symbols_json, ",\"defined\":%s", defined ? "true" : "false" ) ;
    sb_location( &symbols_json, file, line ) ;
    sb_puts( &symbols_json, "}" ) ;
}

void symbols_define( int code, int file, int line, const char * text )
{
    if ( !symbols_enabled ) return ;
    sb_begin( &symbols_json, "name", identifier_name( code ) ) ;
    sb_field( &symbols_json, "kind", "define" ) ;
    sb_field( &symbols_json, "value", text ) ;
    sb_location( &symbols_json, file, line ) ;
    sb_puts( &symbols_json, "}" ) ;
}

/* Module functions: NAME(INT, STRING). "V" takes any variable; "+" marks its type data. */
static void signature_of( char * signature, size_t size, const char * name, const char * params )
{
    const char * p ;
    size_t len ;
    int first = 1 ;

    len = snprintf( signature, size, "%s(", name ) ;
    for ( p = params ? params : "" ; *p && len < size - 32 ; p++ )
    {
        const char * t ;
        switch ( *p )
        {
            case 'I': t = "int" ; break ;
            case 'B': t = "byte" ; break ;
            case 'W': t = "word" ; break ;
            case 'S': t = "string" ; break ;
            case 'P': t = "pointer" ; break ;
            case 'F': t = "float" ; break ;
            case 'V': t = "var" ; break ;
            default:  continue ;
        }
        len += snprintf( signature + len, size - len, "%s%s", first ? "" : ", ", t ) ;
        first = 0 ;
    }
    snprintf( signature + len, size - len, ")" ) ;
}

void symbols_sysproc( const char * name, const char * params, int type )
{
    char signature[1024] ;

    if ( !symbols_enabled || !name ) return ;

    signature_of( signature, sizeof( signature ), name, params ) ;

    sb_begin( &symbols_json, "name", name ) ;
    sb_field( &symbols_json, "kind", "sysproc" ) ;
    sb_field( &symbols_json, "type", basic_type( type ) ) ;
    sb_field( &symbols_json, "signature", signature ) ;
    sb_location( &symbols_json, -1, 0 ) ;
    sb_puts( &symbols_json, "}" ) ;
}

/* Exports of a module the program does not import: "available" in the report. */
void symbols_available_function( const char * module, const char * name, const char * params, int type )
{
    char signature[1024] ;

    if ( !symbols_enabled || !name ) return ;
    signature_of( signature, sizeof( signature ), name, params ) ;
    sb_begin( &available_json, "name", name ) ;
    sb_field( &available_json, "kind", "sysproc" ) ;
    sb_field( &available_json, "type", basic_type( type ) ) ;
    sb_field( &available_json, "signature", signature ) ;
    sb_field( &available_json, "module", module ) ;
    sb_puts( &available_json, "}" ) ;
}

void symbols_available_constant( const char * module, const char * name, int type, int value )
{
    char valuetext[64] ;

    if ( !symbols_enabled || !name ) return ;
    sb_begin( &available_json, "name", name ) ;
    sb_field( &available_json, "kind", "const" ) ;
    sb_field( &available_json, "type", basic_type( type ) ) ;
    if ( type == TYPE_FLOAT )
    {
        float f ;
        memcpy( &f, &value, sizeof( f ) ) ;
        snprintf( valuetext, sizeof( valuetext ), "%g", f ) ;
    }
    else snprintf( valuetext, sizeof( valuetext ), "%d", value ) ;
    if ( type != TYPE_STRING ) sb_field( &available_json, "value", valuetext ) ;
    sb_field( &available_json, "module", module ) ;
    sb_puts( &available_json, "}" ) ;
}

void symbols_include( int file, int line, int included )
{
    if ( !symbols_enabled || file < 0 ) return ;
    if ( includes_json.count++ ) sb_puts( &includes_json, ",\n" ) ;
    sb_printf( &includes_json, "{\"file\":%d,\"line\":%d,\"target\":%d}", file, line, included ) ;
}

/* The lines a process body spans, known once its END is read. */
void symbols_scope( int code, int file, int line, int end_file, int end_line )
{
    if ( !symbols_enabled || file < 0 || end_file != file ) return ;
    sb_begin( &symbols_json, "name", identifier_name( code ) ) ;
    sb_field( &symbols_json, "kind", "scope" ) ;
    sb_printf( &symbols_json, ",\"file\":%d,\"line\":%d,\"end\":%d}", file, line, end_line ) ;
}

/* ---------------------------------------------------------------------- */

static void token_text( char * buffer, size_t size )
{
    switch ( token.type )
    {
        case NUMBER:     snprintf( buffer, size, "%d", token.code ) ; break ;
        case FLOAT:      snprintf( buffer, size, "%f", token.value ) ; break ;
        case STRING:     snprintf( buffer, size, "\"%s\"", string_get( token.code ) ) ; break ;
        case IDENTIFIER:
        case LABEL:      snprintf( buffer, size, "%s", identifier_name( token.code ) ) ; break ;
        default:         buffer[0] = 0 ;
    }
}

void symbols_diagnostic( int error, const char * file, int line, const char * message )
{
    char text[1024] ;
    int i, index = -1 ;

    if ( !symbols_enabled ) return ;

    for ( i = 0 ; file && i < n_files ; i++ ) if ( !strcmp( files[i], file ) ) { index = i ; break ; }

    sb_begin( &diagnostics_json, "severity", error ? "error" : "warning" ) ;
    sb_printf( &diagnostics_json, ",\"file\":%d,\"line\":%d", index, line ) ;
    if ( index < 0 ) sb_field( &diagnostics_json, "path", file ) ;
    sb_field( &diagnostics_json, "message", message ) ;
    token_text( text, sizeof( text ) ) ;
    if ( *text ) sb_field( &diagnostics_json, "token", text ) ;
    sb_puts( &diagnostics_json, "}" ) ;
}

void symbols_available_module( const char * name )
{
    if ( modules_json.data ) sb_puts( &modules_json, "," ) ;
    sb_string( &modules_json, name ) ;
}

void symbols_write( int complete )
{
    FILE * f ;
    int i ;

    if ( !symbols_enabled || written ) return ;
    written = 1 ;
    symbols_static_modules() ;

    f = fopen( output_path, "wb" ) ;
    if ( !f )
    {
        fprintf( stdout, "symbols: cannot write %s\n", output_path ) ;
        return ;
    }

    fprintf( f, "{\"version\":1,\"complete\":%s,\n\"files\":[", complete ? "true" : "false" ) ;
    for ( i = 0 ; i < n_files ; i++ )
    {
        sbuf entry = { 0 } ;
        sb_begin( &entry, "name", files[i] ) ;
        sb_field( &entry, "path", resolved[i] ) ;
        sb_puts( &entry, "}" ) ;
        fprintf( f, "%s%s", i ? ",\n" : "\n", entry.data ) ;
        free( entry.data ) ;
    }
    fprintf( f, "],\n\"includes\":[\n%s],\n", includes_json.data ? includes_json.data : "" ) ;
    fprintf( f, "\"modules\":[%s],\n", modules_json.data ? modules_json.data : "" ) ;
    fprintf( f, "\"diagnostics\":[\n%s],\n", diagnostics_json.data ? diagnostics_json.data : "" ) ;
    fprintf( f, "\"symbols\":[\n%s],\n", symbols_json.data ? symbols_json.data : "" ) ;
    fprintf( f, "\"available\":[\n%s]}\n", available_json.data ? available_json.data : "" ) ;
    fclose( f ) ;
}
