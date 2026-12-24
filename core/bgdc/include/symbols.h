#ifndef __SYMBOLS_H
#define __SYMBOLS_H

/* Symbol report for editors (bgdc --symbols). It lists the declarations the
 * compiler saw, with their file and line, and the first error. bgdc-lsp reads it.
 * Every hook does nothing unless --symbols was given. */

#include "typedef.h"
#include "varspace.h"
#include "procdef.h"

extern int symbols_enabled ;

extern void symbols_set_output( const char * path ) ;
extern void symbols_add_overlay( const char * path, const char * source ) ;
extern const char * symbols_source_for( const char * requested, int file ) ;

extern void symbols_set_module( const char * name ) ;
extern const char * symbols_get_module( void ) ;
extern void symbols_push_container( int code ) ;
extern void symbols_pop_container( void ) ;

extern void symbols_variable( VARSPACE * n, int code, int file, int line, TYPEDEF type ) ;
extern void symbols_param( PROCDEF * proc, int code, int file, int line, TYPEDEF type ) ;
extern void symbols_constant( int code, int file, int line, TYPEDEF type, int value ) ;
extern void symbols_type( int code, int file, int line ) ;
extern void symbols_process( PROCDEF * proc, int file, int line, const char * signature, int defined ) ;
extern void symbols_define( int code, int file, int line, const char * text ) ;
extern void symbols_sysproc( const char * name, const char * params, int type ) ;
extern void symbols_include( int file, int line, int included ) ;
extern void symbols_scope( int code, int file, int line, int end_file, int end_line ) ;

extern void symbols_diagnostic( int error, const char * file, int line, const char * message ) ;
extern void symbols_write( int complete ) ;

/* Modules linked into this bgdc (static builds), listed in the report, and the
   exports of those the program does not import, for auto-import. */
extern void symbols_static_modules( void ) ;
extern void symbols_available_module( const char * name ) ;
extern int  symbols_module_imported( const char * name ) ;
extern void symbols_available_function( const char * module, const char * name, const char * params, int type ) ;
extern void symbols_available_constant( const char * module, const char * name, int type, int value ) ;

#endif
