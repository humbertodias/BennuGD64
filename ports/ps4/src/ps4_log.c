/* Persistent PS4 stdout/stderr and last-resort fatal-signal logging
   (signal number, si_code and fault address). */

#include <fcntl.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "ps4_log.h"
#include "bgd_platform.h"

#define PS4_LOG_PATH "/data/" BGD_PACKAGE_DIR "/bgdi.log"

static volatile sig_atomic_t handling_fatal_signal;
static int ps4_log_fd = -1;

static void ps4_log_write_bytes( const char * data, size_t size )
{
    if ( ps4_log_fd < 0 || !data || !size )
        return;
    write( ps4_log_fd, data, size );
    fsync( ps4_log_fd );
}

void ps4_log_write( const char * message )
{
    if ( !message )
        return;
    ps4_log_write_bytes( message, strlen( message ) );
    ps4_log_write_bytes( "\n", 1 );
}

/* Async-signal-safe formatting helpers for the fatal signal handler. */

static size_t ps4_log_append_text( char * out, size_t at, size_t cap, const char * text )
{
    while ( *text && at < cap )
        out[ at++ ] = *text++;
    return at;
}

static size_t ps4_log_append_uint( char * out, size_t at, size_t cap, unsigned long value )
{
    char digits[ 24 ];
    size_t length = 0;

    do
    {
        digits[ length++ ] = ( char )( '0' + value % 10 );
        value /= 10;
    }
    while ( value && length < sizeof( digits ) );

    while ( length && at < cap )
        out[ at++ ] = digits[ --length ];
    return at;
}

static size_t ps4_log_append_hex( char * out, size_t at, size_t cap, uintptr_t value )
{
    static const char hex[] = "0123456789abcdef";
    char digits[ 2 * sizeof( uintptr_t ) ];
    size_t length = 0;

    do
    {
        digits[ length++ ] = hex[ value & 15U ];
        value >>= 4;
    }
    while ( value && length < sizeof( digits ) );

    while ( length && at < cap )
        out[ at++ ] = digits[ --length ];
    return at;
}

static void ps4_log_fatal_signal( int signal_number, siginfo_t * info, void * context )
{
    char line[ 128 ];
    size_t length = 0;

    ( void ) context;

    if ( handling_fatal_signal )
        _exit( 128 + signal_number );
    handling_fatal_signal = 1;

    length = ps4_log_append_text( line, length, sizeof( line ), "bgdi: fatal signal " );
    length = ps4_log_append_uint( line, length, sizeof( line ),
                                  ( unsigned long )( signal_number < 0 ? -signal_number : signal_number ) );
    if ( info )
    {
        length = ps4_log_append_text( line, length, sizeof( line ), " code=" );
        length = ps4_log_append_uint( line, length, sizeof( line ),
                                      ( unsigned long )( unsigned int ) info->si_code );
        length = ps4_log_append_text( line, length, sizeof( line ), " address=0x" );
        length = ps4_log_append_hex( line, length, sizeof( line ), ( uintptr_t ) info->si_addr );
    }
    if ( length < sizeof( line ) )
        line[ length++ ] = '\n';
    ps4_log_write_bytes( line, length );

    signal( signal_number, SIG_DFL );
    raise( signal_number );
    _exit( 128 + signal_number );
}

static void ps4_log_install_signal_handlers( void )
{
    static const int signals[] = { SIGABRT, SIGBUS, SIGFPE, SIGILL, SIGSEGV };
    struct sigaction action;
    size_t n;

    memset( &action, 0, sizeof( action ) );
    sigemptyset( &action.sa_mask );
    /* OpenOrbis <signal.h> maps sa_sigaction to __sa_handler.sa_sigaction,
       but the union member is named __sa_sigaction: set it directly. */
    action.__sa_handler.__sa_sigaction = ps4_log_fatal_signal;
    action.sa_flags = SA_SIGINFO;

    for ( n = 0; n < sizeof( signals ) / sizeof( signals[ 0 ] ); n++ )
        sigaction( signals[ n ], &action, NULL );
}

int ps4_log_initialize( void )
{
    mkdir( "/data", 0777 );
    mkdir( "/data/" BGD_PACKAGE_DIR, 0777 );

    ps4_log_fd = open( PS4_LOG_PATH,
                       O_WRONLY | O_CREAT | O_TRUNC | O_APPEND, 0666 );
    if ( ps4_log_fd < 0 )
        return -1;

    ps4_log_write( "bgdi: low-level log started" );
    ps4_log_install_signal_handlers();

    freopen( PS4_LOG_PATH, "a", stderr );
    freopen( PS4_LOG_PATH, "a", stdout );
    setvbuf( stdout, NULL, _IONBF, 0 );
    setvbuf( stderr, NULL, _IONBF, 0 );
    ps4_log_write( "bgdi: stdio redirect returned" );
    return 0;
}
