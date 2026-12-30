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
#include <ctype.h>

#include "bgdc.h"
#include "pslang.h"
#include "vm_optable.h"
#include "bgdcore_native.h"

/* The C this writes is for vm_native.h's VMN_FORMAT (core/bgdrtm/src). */
#define VMN_FORMAT_WRITTEN 1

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
    int          pop ;          /* vm_optable.h: values it needs, -1 A + 1, -2 the system function's parameters */
    int          push ;         /* values it leaves, -1 A + 1 */
}
native_op ;

#define NATIVE_OP_ENTRY( c, m, l, po, pu ) { ( c ), #m, ( l ), ( po ), ( pu ) },
static const native_op native_ops[] = { VMOP_TABLE( NATIVE_OP_ENTRY, NATIVE_OP_ENTRY ) { -1, NULL, 0, 0, 0 } } ;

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

/* The system function of a SYSCALL or SYSPROC, by its code. */
static const SYSPROC * native_sysproc( int code )
{
    const SYSPROC * s ;
    for ( s = sysprocs ; s->name && s->code != code ; s++ ) ;
    return s->name ? s : NULL ;
}

/* Mode L (vm_native.h) keeps the stack values in a local array, so it needs
   the depth of the stack before every instruction. */
#define NATIVE_MAX_DEPTH    256

static int native_reach( int * depth, const char * starts, int size, int * work, int * nwork, int target, int d )
{
    if ( target < 0 || target >= size || !starts[target] ) return 0 ;  /* off the code or into an instruction */
    if ( depth[target] == -1 )
    {
        depth[target] = d ;
        work[( *nwork )++] = target ;
        return 1 ;
    }
    return depth[target] == d ;
}

/* Works out depth[k], the number of values on the stack before instruction
   k, -1 where no path from an entry reaches it. The entries are the start,
   ONEXIT and ON ERROR code, at depth 0; FRAME, CALL and CLONE resume at the
   next instruction, which the paths reach. Returns the most values the
   stack holds, or -1 when mode L can't be used: CALL label (its return
   offsets go on the stack, and its code runs at any depth), a jump into
   an instruction or off the code, code that runs off its end, two paths
   that reach an instruction with different depths, or an instruction with
   fewer values than it needs. */
static int native_depths( PROCDEF * proc, const char * starts, int * depth, char * why, size_t whylen )
{
    const int * code = proc->code.data ;
    int size = proc->code.current ;
    int * work = malloc( ( size + 4 ) * sizeof( int ) ) ;
    int nwork = 0, max = 0, ok = 1, k ;

    for ( k = 0; k <= size; k++ ) depth[k] = -1 ;

    snprintf( why, whylen, "an entry point" ) ;
    ok = native_reach( depth, starts, size, work, &nwork, 0, 0 ) ;
    if ( ok && proc->exitcode > 0 )  ok = native_reach( depth, starts, size, work, &nwork, proc->exitcode, 0 ) ;
    if ( ok && proc->errorcode > 0 ) ok = native_reach( depth, starts, size, work, &nwork, proc->errorcode, 0 ) ;
    for ( k = 0; ok && k < size; k += native_length( code[k] ) )
        if ( ( code[k] == MN_EXITHNDLR || code[k] == MN_ERRHNDLR ) && k + 1 < size && code[k + 1] > 0 )
            ok = native_reach( depth, starts, size, work, &nwork, code[k + 1], 0 ) ;

    while ( ok && nwork )
    {
        int at = work[--nwork], d = depth[at], op = code[at], len = native_length( op ) ;
        int arg = len == 2 && at + 1 < size ? code[at + 1] : 0 ;
        int pop = 0, push = 0, next = 1, jump = 0, nd ;
        const native_op * sop = native_op_find( op ) ;

        snprintf( why, whylen, "instruction %d", at ) ;
        if ( op == MN_SYSCALL || op == MN_SYSPROC )
        {
            const SYSPROC * s = native_sysproc( arg ) ;
            if ( !s ) { snprintf( why, whylen, "unknown system function at %d", at ) ; ok = 0 ; break ; }
            pop = s->params ;
            push = op == MN_SYSCALL ;
        }
        else if ( sop && sop->length == len )
        {
            pop  = sop->pop  == -1 ? arg + 1 : sop->pop ;
            push = sop->push == -1 ? arg + 1 : sop->push ;
            if ( pop < 0 || push < 0 ) { ok = 0 ; break ; }
        }
        else
        {
            switch ( op )
            {
                case MN_JUMP:       next = 0 ; jump = 1 ; break ;
                case MN_JTRUE:
                case MN_JFALSE:     pop = 1 ; jump = 1 ; break ;
                case MN_JTTRUE:
                case MN_JTFALSE:    pop = push = 1 ; jump = 1 ; break ;
                case MN_JNOCASE:    jump = 1 ; break ;
                case MN_CLONE:      jump = 1 ; break ;     /* the copy goes on at the next instruction */
                case MN_CALL:
                case MN_PROC:
                {
                    PROCDEF * callee = procdef_get( arg ) ;
                    if ( !callee ) { ok = 0 ; break ; }
                    pop = callee->params ;
                    push = op == MN_CALL ;
                    break ;
                }
                case MN_TYPE:       push = 1 ; break ;
                case MN_FRAME:      pop = 1 ; break ;      /* resumes at the next instruction */
                case MN_END:        next = 0 ; break ;
                case MN_RETURN:     pop = 1 ; next = 0 ; break ;
                case MN_SENTENCE:   break ;
                case MN_NCALL:      snprintf( why, whylen, "CALL label at %d", at ) ; ok = 0 ; break ;
                default:            next = 0 ; break ;     /* VMN_FALLBACK: the interpreter goes on */
            }
            if ( !ok ) break ;
        }

        if ( d < pop ) { snprintf( why, whylen, "%d values before instruction %d, which needs %d", d, at, pop ) ; ok = 0 ; break ; }
        nd = d - pop + push ;
        if ( nd > max ) max = nd ;
        if ( jump && !native_reach( depth, starts, size, work, &nwork, arg, nd ) )
        {
            snprintf( why, whylen, "jump at %d to %d with %d values (%d there)", at, arg, nd, arg >= 0 && arg < size ? depth[arg] : -1 ) ;
            ok = 0 ; break ;
        }
        if ( next && !native_reach( depth, starts, size, work, &nwork, at + len, nd ) )
        {
            snprintf( why, whylen, "instruction %d goes on to %d with %d values (%d there)", at, at + len, nd, at + len < size ? depth[at + len] : -1 ) ;
            ok = 0 ; break ;
        }
    }

    free( work ) ;
    if ( ok && max > NATIVE_MAX_DEPTH ) { snprintf( why, whylen, "%d values on the stack", max ) ; ok = 0 ; }
    return ok ? max : -1 ;
}

/* A game without the interpreter (BGD_STANDALONE) has no bgdrtm, which
 * finds the modules: the C hands bgdcore the modules the program imports,
 * from the static table of fake_dl.h, and only those are linked. */
static void native_write_modules( FILE * f )
{
    int n ;
    const char * name, * c ;

    fprintf( f, "#ifdef BGD_STANDALONE\n#define FAKE_DL_ONLY_IMPORTS\n" ) ;
    for ( n = 0; n < nimports; n++ )
    {
        name = string_get( imports[n] ) ;
        for ( c = name ; *c && ( isalnum( ( unsigned char ) *c ) || *c == '_' ) ; c++ ) ;
        if ( !*c ) fprintf( f, "#define FAKE_DL_IMPORT_%s\n", name ) ;
    }
    fprintf( f, "#include <string.h>\n#include \"fake_dl.h\"\n#include \"bgc_modules.h\"\n\n" ) ;
    fprintf( f, "static const char * const bgdn_imports[] =\n{\n" ) ;
    for ( n = 0; n < nimports; n++ ) fprintf( f, "    \"%s\",\n", string_get( imports[n] ) ) ;
    fprintf( f, "    NULL\n};\n\n" ) ;
    fprintf( f,
        "/* In place of bgdrtm's (core/bgdrtm/src/sysprocs.c). */\n"
        "void sysproc_init()\n"
        "{\n"
        "    unsigned int n ;\n"
        "    int k ;\n"
        "    __FAKE_DL * fdl ;\n"
        "    BGC_MODULE m ;\n"
        "\n"
        "    fake_dl_init() ;\n"
        "    for ( n = 0; n < dcb.data.NImports; n++ )\n"
        "    {\n"
        "        const char * name = string_get( dcb.imports[n] ) ;\n"
        "        for ( k = 0; bgdn_imports[k] && strcmp( bgdn_imports[k], name ); k++ ) ;\n"
        "        for ( fdl = __fake_dl; fdl->dlname && strcmp( fdl->dlname, name ); fdl++ ) ;\n"
        "        if ( !bgdn_imports[k] || !fdl->dlname )\n"
        "        {\n"
        "            fprintf( stderr, \"bgdi: module %%s is not in this game\\n\", name ) ;\n"
        "            exit( 1 ) ;\n"
        "        }\n"
        "        memset( &m, 0, sizeof( m ) ) ;\n"
        "        m.name                      = name ;\n"
        "        m.globals_fixup             = fdl->globals_fixup ;\n"
        "        m.locals_fixup              = fdl->locals_fixup ;\n"
        "        m.functions_exports         = fdl->functions_exports ;\n"
        "        m.module_initialize         = ( FN_HOOK ) fdl->module_initialize ;\n"
        "        m.module_finalize           = ( FN_HOOK ) fdl->module_finalize ;\n"
        "        m.instance_create_hook      = fdl->instance_create_hook ;\n"
        "        m.instance_destroy_hook     = fdl->instance_destroy_hook ;\n"
        "        m.instance_pre_execute_hook = fdl->instance_pre_execute_hook ;\n"
        "        m.instance_pos_execute_hook = fdl->instance_pos_execute_hook ;\n"
        "        m.process_exec_hook         = fdl->process_exec_hook ;\n"
        "        m.handler_hooks             = fdl->handler_hooks ;\n"
        "        bgc_module_load( &m ) ;\n"
        "    }\n"
        "    bgc_modules_ready() ;\n"
        "}\n"
        "#endif\n\n" ) ;
}

/* Instructions written as VMN_FALLBACK: the interpreter runs them. */
static int native_untranslated = 0 ;

/* One instruction, after its label. */
static void native_write_instr( FILE * f, const int * code, int size, int k, const char * starts, int * stubs, int * nstubs )
{
    int op = code[k] ;
    int arg = native_length( op ) == 2 && k + 1 < size ? code[k + 1] : 0 ;
    const native_op * sop = native_op_find( op ) ;
    const native_bgc * b = op == MN_SYSCALL ? native_bgc_find( arg ) : NULL ;
    char label[32] ;

    if ( b )
    {
        native_write_bgc( f, b ) ;
        return ;
    }

    if ( sop && sop->length == native_length( op ) )
    {
        fprintf( f, "%s( %d ) ;\n", sop->macro, arg ) ;
        return ;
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
                for ( s = 0; s < *nstubs && stubs[s] != arg; s++ ) ;
                if ( s == *nstubs ) stubs[( *nstubs )++] = arg ;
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
            native_untranslated++ ;
            break ;
    }
}

/* BGDC_NATIVE_MODE=P writes every process in mode P, to compare the modes. */
static int native_mode_l_allowed( void )
{
    const char * mode = getenv( "BGDC_NATIVE_MODE" ) ;
    return !mode || strcmp( mode, "P" ) ;
}

static void native_write_proc( FILE * f, PROCDEF * proc, int index )
{
    const int * code = proc->code.data ;
    int size = proc->code.current ;
    char * starts = native_starts( code, size ) ;
    char * steps = calloc( size + 1, 1 ) ;
    char * resume = calloc( size + 1, 1 ) ;
    int * depth = malloc( ( size + 1 ) * sizeof( int ) ) ;
    int * stubs = calloc( size + 1, sizeof( int ) ) ;
    int nstubs = 0 ;
    char label[32], why[96] = "BGDC_NATIVE_MODE=P" ;
    int k, prev = -1, max, local ;

    /* VMN_STEP goes before the instructions that follow one that changes
       state; mode L can be entered at those, after FRAME, and at the start,
       ONEXIT and ON ERROR code (where the instance's code pointer can be). */
    for ( k = 0; k < size; k += native_length( code[k] ) )
    {
        if ( prev >= 0 )
        {
            int op = code[prev] ;
            int arg = native_length( op ) == 2 && prev + 1 < size ? code[prev + 1] : 0 ;
            const native_bgc * b = op == MN_SYSCALL ? native_bgc_find( arg ) : NULL ;
            steps[k] = ( char ) native_changes_state( op, native_op_find( op ), b != NULL ) ;
            resume[k] = steps[k] || op == MN_FRAME ;
        }
        prev = k ;
    }
    resume[0] = 1 ;
    if ( proc->exitcode > 0 && proc->exitcode < size )   resume[proc->exitcode] = 1 ;
    if ( proc->errorcode > 0 && proc->errorcode < size ) resume[proc->errorcode] = 1 ;
    for ( k = 0; k < size; k += native_length( code[k] ) )
        if ( ( code[k] == MN_EXITHNDLR || code[k] == MN_ERRHNDLR ) && k + 1 < size && code[k + 1] > 0 && code[k + 1] < size )
            resume[code[k + 1]] = 1 ;

    max = native_mode_l_allowed() ? native_depths( proc, starts, depth, why, sizeof( why ) ) : -1 ;
    local = max >= 0 ;

    if ( local )
    {
        /* vs[] holds one value more than the deepest point: CALL writes there. */
        fprintf( f, "#undef VMN_MODE\n#define VMN_MODE L\n\n" ) ;
        fprintf( f, "/* %s: mode L, at most %d values */\nstatic int bgdn_proc_%d( INSTANCE * r )\n{\n    VMN_LOCALS_L( %d ) ;\n\n",
                 identifier_name( proc->identifier ), max, index, max + 1 ) ;

        fprintf( f, "    switch ( ptr - code )\n    {\n" ) ;
        for ( k = 0; k < size; k++ )
            if ( starts[k] && resume[k] && depth[k] >= 0 ) fprintf( f, "        case %d: VMN_CHECK_DEPTH( %d, %d ) ; break ;\n", k, k, depth[k] ) ;
        fprintf( f, "        default: VMN_FALLBACK_MEM( ptr - code ) ;\n    }\n\n" ) ;
        fprintf( f, "    VMN_ENTER() ;\n    VMN_STEP_ENTRY( ptr - code ) ;\n    switch ( ptr - code )\n    {\n" ) ;
        for ( k = 0; k < size; k++ )
        {
            int v ;
            if ( !starts[k] || !resume[k] || depth[k] < 0 ) continue ;
            fprintf( f, "        case %d: ", k ) ;
            for ( v = 0; v < depth[k]; v++ ) fprintf( f, "VMN_LOAD( %d ) ; ", v ) ;
            fprintf( f, "goto L%d ;\n", k ) ;
        }
        fprintf( f, "        default: VMN_FALLBACK_MEM( ptr - code ) ;\n    }\n\n" ) ;

        /* Instructions no path reaches are left out. */
        for ( k = 0; k < size; k += native_length( code[k] ) )
        {
            if ( depth[k] < 0 ) continue ;
            int op = code[k], np = -1 ;
            fprintf( f, "L%d: sp = vs + %d ; ", k, depth[k] ) ;
            if ( steps[k] ) fprintf( f, "VMN_STEP( %d ) ; ", k ) ;
            /* The parameters as a constant for VM_NPARAMS, as native_depths counted them. */
            if ( ( op == MN_SYSCALL && !native_bgc_find( code[k + 1] ) ) || op == MN_SYSPROC )
                np = native_sysproc( code[k + 1] )->params ;
            else if ( op == MN_CALL || op == MN_PROC )
                np = procdef_get( code[k + 1] )->params ;
            if ( np >= 0 ) fprintf( f, "{ enum { vmn_np = %d } ; ", np ) ;
            native_write_instr( f, code, size, k, starts, stubs, &nstubs ) ;
            if ( np >= 0 ) fprintf( f, "    }\n" ) ;
        }
        fprintf( f, "    return 0 ; /* not reached: no path runs off the end */\n" ) ;
    }
    else
    {
        fprintf( f, "#undef VMN_MODE\n#define VMN_MODE P\n\n" ) ;
        fprintf( f, "/* %s: mode P (%s) */\nstatic int bgdn_proc_%d( INSTANCE * r )\n{\n    VMN_LOCALS ;\n\n", identifier_name( proc->identifier ), why, index ) ;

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
            if ( steps[k] ) fprintf( f, "L%d: VMN_STEP( %d ) ; ", k, k ) ;
            else            fprintf( f, "L%d: ", k ) ;
            native_write_instr( f, code, size, k, starts, stubs, &nstubs ) ;
        }

        /* Code that runs off its end: same as the interpreter, which reads on. */
        fprintf( f, "    VMN_FALLBACK( %d ) ;\n", size ) ;

        for ( k = 0; k < nstubs; k++ )
        {
            native_target( label, sizeof( label ), starts, size, stubs[k] ) ;
            fprintf( f, "%s: ptr = code + %d ; goto vmn_dispatch ;\n", label, stubs[k] ) ;
        }
    }

    /* Every goto vmn_leave has copied the stack out (VM_SYNC_OUT) already. */
    fprintf( f, "\nvmn_leave:\n    return instance_go_leave( r, ptr, return_value ) ;\n}\n\n" ) ;

    free( stubs ) ;
    free( depth ) ;
    free( resume ) ;
    free( steps ) ;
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

int native_c_untranslated( void )
{
    return native_untranslated ;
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

    native_untranslated = 0 ;
    fprintf( f, "/* Written by bgdc --native from %s: compiling the program again replaces it. */\n\n", source ? source : "?" ) ;
    fprintf( f, "#include \"vm_native.h\"\n#include \"bgc.h\"\n\n" ) ;
    /* VMN_FORMAT of the vm_native.h this bgdc was built with. */
    fprintf( f, "#if !defined( VMN_FORMAT ) || VMN_FORMAT != %d\n"
                "#error \"This C was written by another BennuGD64's bgdc: write it again with this one's\"\n"
                "#endif\n\n", VMN_FORMAT_WRITTEN ) ;
    fprintf( f, "#if defined( __GNUC__ ) || defined( __clang__ )\n#pragma GCC diagnostic ignored \"-Wunused-label\"\n#endif\n\n" ) ;

    for ( n = 0; n < procdef_count; n++ )
    {
        if ( !procs[n]->code.current ) continue ;
        {
            int before = native_untranslated ;
            native_write_proc( f, procs[n], n ) ;
            if ( native_untranslated > before )
                fprintf( stdout, "bgdc --native: %d instructions of %s are left to the interpreter\n",
                         native_untranslated - before, identifier_name( procs[n]->identifier ) ) ;
        }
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

    /* A game without the interpreter (BGD_STANDALONE) can't run them. */
    fprintf( f, "/* Instructions left to the interpreter: %d. */\n", native_untranslated ) ;
    if ( native_untranslated )
        fprintf( f, "#ifdef BGD_STANDALONE\n"
                    "#error \"%d instructions of this program need the interpreter (bgdc --native lists them): build it with bgdi's runtime\"\n"
                    "#endif\n\n", native_untranslated ) ;

    native_write_modules( f ) ;

    if ( !native_write_dcb( f, dcbname ) )
    {
        fclose( f ) ;
        remove( filename ) ;
        return 0 ;
    }

    fclose( f ) ;
    return 1 ;
}
