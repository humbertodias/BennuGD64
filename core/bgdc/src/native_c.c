/*
 * bgdc --native <file.c>: writes the compiled processes as C (doc/native.md).
 *
 * Every process becomes a function that runs its bytecode with the dispatch
 * loop unrolled: one C label per instruction (L<offset>), the straight-line
 * instructions as the VMOP_* macros that the interpreter also expands
 * (vm_optable.h, core/bgdrtm/src/vm_ops.h) and the rest as the VMN_* macros of
 * core/bgdrtm/src/vm_native.h. The DCB goes in the C too, as bgd_native_dcb[]:
 * the runtime loads it from memory and still uses its data, strings and
 * process table, and checks that the code is the same.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "bgdc.h"
#include "pslang.h"
#include "vm_optable.h"
#include "bgdcore_native.h"

extern PROCDEF ** procs ;
extern SYSPROC sysprocs[] ;

/* System functions that bgdcore implements: called directly (bgdcore_native.h). */
typedef struct
{
    const char * name ;
    const char * paramtypes ;
    char         result ;       /* 'F', 'I', 'B' or 'S' */
    const char * func ;
}
native_bgc ;

#define NATIVE_BGC_ENTRY( n, p, r, f ) { n, p, #r[0], #f },
static const native_bgc native_bgcs[] = { BGDCORE_NATIVE_TABLE( NATIVE_BGC_ENTRY ) { NULL, NULL, 0, NULL } } ;

/* The direct call for a SYSCALL of code, or NULL to call it as the interpreter does. */
static const native_bgc * native_bgc_find( int code )
{
    const SYSPROC * s ;
    const native_bgc * b ;

    for ( s = sysprocs ; s->name && s->code != code ; s++ ) ;
    if ( !s->name ) return NULL ;
    for ( b = native_bgcs ; b->name ; b++ )
    {
        if ( strcmp( b->name, s->name ) || strcmp( b->paramtypes, s->paramtypes ) ) continue ;
        if ( ( b->result == 'F' && s->type == TYPE_FLOAT ) || ( b->result == 'I' && s->type == TYPE_INT ) ||
             ( b->result == 'B' && s->type == TYPE_BYTE ) || ( b->result == 'S' && s->type == TYPE_STRING ) )
            return b ;
    }
    return NULL ;
}

/* VMN_BGC_F( 2, bgc_math_pow( VMN_ARG_F( 0 ), VMN_ARG_F( 1 ) ), )
   VMN_BGC_I( 2, bgc_str_find0( VMN_ARG_S( 0 ), VMN_ARG_S( 1 ) ), VMN_DISCARD( 0 ) ; VMN_DISCARD( 1 ) ; ) */
static void native_write_bgc( FILE * f, const native_bgc * b )
{
    int n, count = ( int ) strlen( b->paramtypes ) ;

    fprintf( f, "VMN_BGC_%c( %d, %s(", b->result == 'F' || b->result == 'S' ? b->result : 'I', count, b->func ) ;
    for ( n = 0; n < count; n++ )
        fprintf( f, "%s VMN_ARG_%c( %d )", n ? "," : "", b->paramtypes[n], n ) ;
    fprintf( f, " )," ) ;
    for ( n = 0; n < count; n++ )
        if ( b->paramtypes[n] == 'S' ) fprintf( f, " VMN_DISCARD( %d ) ;", n ) ;
    fprintf( f, " ) ;\n" ) ;
}

typedef struct
{
    int          code ;
    const char * macro ;
    int          length ;
}
native_op ;

#define NATIVE_OP_ENTRY( c, m, l ) { ( c ), #m, ( l ) },
static const native_op native_ops[] = { VMOP_TABLE( NATIVE_OP_ENTRY, NATIVE_OP_ENTRY ) { -1, NULL, 0 } } ;

static const native_op * native_op_find( int code )
{
    const native_op * op ;
    for ( op = native_ops ; op->macro ; op++ )
        if ( op->code == code ) return op ;
    return NULL ;
}

/* Must match bgd_native_code_hash (core/bgdrtm/src/native.c). */
static uint32_t native_code_hash( const int * code, int words )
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

static int native_length( int op )
{
    return MN_PARAMS( op ) ? 2 : 1 ;
}

/* Marks the offsets where an instruction starts. */
static char * native_starts( const int * code, int size )
{
    char * starts = calloc( size + 1, 1 ) ;
    int k = 0 ;
    while ( k < size )
    {
        starts[k] = 1 ;
        k += native_length( code[k] ) ;
    }
    return starts ;
}

/* Whether an instruction can change what VMN_STEP checks: the instance's
   STATUS, must_exit or the stack. Within one instance only these can: system
   functions (not bgdcore's direct calls, which compute only), running another
   process (CALL, PROC, CLONE), and stores through a pointer, which may point
   at STATUS.
   VMN_STEP runs after them, and once on entering the code (vmn_dispatch);
   other instructions go without it. Jumps need none: a loop of instructions
   that change nothing cannot be killed in between, in the interpreter
   either, as no other process runs meanwhile. */
static int native_changes_state( int op, const native_op * sop, int direct )
{
    /* The instructions that store through a pointer, in every type variant:
       VMOP_[BYTE_|WORD_|FLOAT_]<name>[_STRING|_UNSIGNED], name one of these
       or VAR<operation> (VARADD, VARROL...). */
    static const char * const writers[] = {
        "LET", "LETNP", "INC", "DEC", "POSTINC", "POSTDEC", "STRACAT", "STR2A", "SYSCALL", "SYSPROC", NULL
    } ;
    static const char * const types[] = { "BYTE_", "WORD_", "FLOAT_", NULL } ;
    static const char * const suffixes[] = { "_STRING", "_UNSIGNED", NULL } ;
    char name[64] ;
    const char * m ;
    size_t len ;
    int n ;

    if ( direct ) return 0 ;
    if ( op == MN_CALL || op == MN_PROC || op == MN_CLONE ) return 1 ;
    if ( !sop || strncmp( sop->macro, "VMOP_", 5 ) ) return 0 ;

    m = sop->macro + 5 ;
    for ( n = 0; types[n]; n++ )
        if ( !strncmp( m, types[n], strlen( types[n] ) ) ) { m += strlen( types[n] ) ; break ; }
    if ( strlen( m ) >= sizeof( name ) ) return 1 ;
    strcpy( name, m ) ;
    len = strlen( name ) ;
    for ( n = 0; suffixes[n]; n++ )
    {
        size_t sl = strlen( suffixes[n] ) ;
        if ( len > sl && !strcmp( name + len - sl, suffixes[n] ) ) { name[len - sl] = 0 ; break ; }
    }

    if ( !strncmp( name, "VAR", 3 ) ) return 1 ;
    for ( n = 0; writers[n]; n++ )
        if ( !strcmp( name, writers[n] ) ) return 1 ;
    return 0 ;
}

/* A jump target: its label, or a stub that dispatches at run time. */
static void native_target( char * out, size_t len, const char * starts, int size, int target )
{
    if ( target >= 0 && target < size && starts[target] )
        snprintf( out, len, "L%d", target ) ;
    else
        snprintf( out, len, target < 0 ? "XM%d" : "X%d", target < 0 ? -target : target ) ;
}

static void native_write_proc( FILE * f, PROCDEF * proc, int index )
{
    const int * code = proc->code.data ;
    int size = proc->code.current ;
    char * starts = native_starts( code, size ) ;
    int * stubs = calloc( size + 1, sizeof( int ) ) ;
    int nstubs = 0 ;
    char label[32] ;
    int k, step = 0 ;

    fprintf( f, "/* %s */\nstatic int bgdn_proc_%d( INSTANCE * r )\n{\n    VMN_LOCALS ;\n\n", identifier_name( proc->identifier ), index ) ;

    /* Entered elsewhere than at an instruction: the interpreter runs it. */
    fprintf( f, "    switch ( ptr - code )\n    {\n" ) ;
    for ( k = 0; k < size; k++ )
        if ( starts[k] ) fprintf( f, "        case %d:\n", k ) ;
    fprintf( f, "            break ;\n        default:\n            VMN_FALLBACK( ptr - code ) ;\n    }\n\n" ) ;
    fprintf( f, "    VMN_ENTER() ;\n\nvmn_dispatch:\n    VMN_STEP( ptr - code ) ;\n    switch ( ptr - code )\n    {\n" ) ;
    for ( k = 0; k < size; k++ )
        if ( starts[k] ) fprintf( f, "        case %d: goto L%d ;\n", k, k ) ;
    fprintf( f, "        default: VMN_FALLBACK( ptr - code ) ;\n    }\n\n" ) ;

    for ( k = 0; k < size; k += native_length( code[k] ) )
    {
        int op = code[k] ;
        int arg = native_length( op ) == 2 && k + 1 < size ? code[k + 1] : 0 ;
        const native_op * sop = native_op_find( op ) ;
        const native_bgc * b = op == MN_SYSCALL ? native_bgc_find( arg ) : NULL ;

        if ( step ) fprintf( f, "L%d: VMN_STEP( %d ) ; ", k, k ) ;
        else        fprintf( f, "L%d: ", k ) ;
        step = native_changes_state( op, sop, b != NULL ) ;

        if ( b )
        {
            native_write_bgc( f, b ) ;
            continue ;
        }

        if ( sop && sop->length == native_length( op ) )
        {
            fprintf( f, "%s( %d ) ;\n", sop->macro, arg ) ;
            continue ;
        }

        switch ( op )
        {
            case MN_JUMP:
            case MN_JTRUE:
            case MN_JFALSE:
            case MN_JTTRUE:
            case MN_JTFALSE:
            case MN_JNOCASE:
            case MN_CLONE:
            case MN_NCALL:
            {
                const char * name =
                    op == MN_JUMP    ? "VMN_JUMP"    : op == MN_JTRUE   ? "VMN_JTRUE"   :
                    op == MN_JFALSE  ? "VMN_JFALSE"  : op == MN_JTTRUE  ? "VMN_JTTRUE"  :
                    op == MN_JTFALSE ? "VMN_JTFALSE" : op == MN_JNOCASE ? "VMN_JNOCASE" :
                    op == MN_CLONE   ? "VMN_CLONE"   : "VMN_NCALL" ;
                native_target( label, sizeof( label ), starts, size, arg ) ;
                if ( label[0] == 'X' )
                {
                    int s ;
                    for ( s = 0; s < nstubs && stubs[s] != arg; s++ ) ;
                    if ( s == nstubs ) stubs[nstubs++] = arg ;
                }
                if ( op == MN_CLONE || op == MN_NCALL )
                    fprintf( f, "%s( %d, %s ) ;\n", name, k, label ) ;
                else
                    fprintf( f, "%s( %s ) ;\n", name, label ) ;
                break ;
            }

            case MN_CALL:     fprintf( f, "VMN_CALL( %d, 1, %d ) ;\n", k, arg ) ; break ;
            case MN_PROC:     fprintf( f, "VMN_CALL( %d, 0, %d ) ;\n", k, arg ) ; break ;
            case MN_TYPE:     fprintf( f, "VMN_TYPE( %d ) ;\n", arg ) ; break ;
            case MN_FRAME:    fprintf( f, "VMN_FRAME( %d ) ;\n", k ) ; break ;
            case MN_END:      fprintf( f, "VMN_END( %d ) ;\n", k ) ; break ;
            case MN_RETURN:   fprintf( f, "VMN_RETURN( %d ) ;\n", k ) ; break ;
            case MN_SENTENCE: fprintf( f, "VMN_SENTENCE( %d ) ;\n", arg ) ; break ;

            default:
                /* Not translated: the interpreter runs it (and reports it if unknown). */
                fprintf( f, "VMN_FALLBACK( %d ) ; /* opcode 0x%X */\n", k, op ) ;
                break ;
        }
    }

    /* Code that runs off its end: same as the interpreter, which reads on. */
    fprintf( f, "    VMN_FALLBACK( %d ) ;\n", size ) ;

    for ( k = 0; k < nstubs; k++ )
    {
        native_target( label, sizeof( label ), starts, size, stubs[k] ) ;
        fprintf( f, "%s: ptr = code + %d ; goto vmn_dispatch ;\n", label, stubs[k] ) ;
    }

    fprintf( f, "\nvmn_leave:\n    VM_SYNC_OUT ;\n    return instance_go_leave( r, ptr, return_value ) ;\n}\n\n" ) ;

    free( stubs ) ;
    free( starts ) ;
}

/* Writes the DCB file as bgd_native_dcb[], which the native runtime loads
   from memory (dcb_load_mem). */
static int native_write_dcb( FILE * f, const char * dcbname )
{
    FILE * in = fopen( dcbname, "rb" ) ;
    unsigned char chunk[4096] ;
    size_t got, k ;
    long total = 0 ;

    if ( !in )
    {
        fprintf( stdout, "ERROR: can't read %s to embed it\n", dcbname ) ;
        return 0 ;
    }

    fprintf( f, "/* The DCB: globals, strings, types, imports, the process table and the\n"
                "   bytecode, which the runtime still uses (doc/native.md). */\n" ) ;
    fprintf( f, "const unsigned char bgd_native_dcb[] =\n{" ) ;
    while ( ( got = fread( chunk, 1, sizeof( chunk ), in ) ) > 0 )
    {
        for ( k = 0; k < got; k++, total++ )
            fprintf( f, "%s0x%02X,", ( total % 16 ) ? " " : "\n    ", chunk[k] ) ;
    }
    fclose( in ) ;
    if ( !total ) fprintf( f, "\n    0" ) ;
    fprintf( f, "\n};\nconst int bgd_native_dcb_size = %ld ;\n\n", total ) ;
    return total > 0 ;
}

int native_c_write( const char * filename, const char * source, const char * dcbname )
{
    FILE * f = fopen( filename, "w" ) ;
    int n, count = 0 ;

    if ( !f )
    {
        fprintf( stdout, "ERROR: can't open %s\n", filename ) ;
        return 0 ;
    }

    fprintf( f, "/* Written by bgdc --native from %s. Do not edit: compile it again. */\n\n", source ? source : "?" ) ;
    fprintf( f, "#include \"vm_native.h\"\n#include \"bgc.h\"\n\n" ) ;
    fprintf( f, "#if defined( __GNUC__ ) || defined( __clang__ )\n#pragma GCC diagnostic ignored \"-Wunused-label\"\n#endif\n\n" ) ;

    for ( n = 0; n < procdef_count; n++ )
    {
        if ( !procs[n]->code.current ) continue ;
        native_write_proc( f, procs[n], n ) ;
        count++ ;
    }

    fprintf( f, "static const BGD_NATIVE_PROC bgdn_procs[] =\n{\n" ) ;
    for ( n = 0; n < procdef_count; n++ )
    {
        if ( !procs[n]->code.current ) continue ;
        fprintf( f, "    { \"%s\", %d, %d, 0x%08Xu, bgdn_proc_%d },\n",
                 identifier_name( procs[n]->identifier ), n, procs[n]->code.current,
                 native_code_hash( procs[n]->code.data, procs[n]->code.current ), n ) ;
    }
    if ( !count ) fprintf( f, "    { NULL, 0, 0, 0, NULL },\n" ) ;
    fprintf( f, "};\n\n" ) ;

    fprintf( f, "void bgd_native_install( void )\n{\n    bgd_native_register( bgdn_procs, %d ) ;\n}\n\n", count ) ;

    if ( !native_write_dcb( f, dcbname ) )
    {
        fclose( f ) ;
        remove( filename ) ;
        return 0 ;
    }

    fclose( f ) ;
    return 1 ;
}
