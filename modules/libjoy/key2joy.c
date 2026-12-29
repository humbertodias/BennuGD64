#include <stdio.h>
#include <string.h>

#include "key2joy.h"
#include "bgd_platform.h"

#ifdef KEY2JOY_TEST
typedef int SDL_Scancode;
#define SDL_SCANCODE_UNKNOWN 0
#define SDL_SCANCODE_A 4
#define SDL_SCANCODE_B 5
#define SDL_SCANCODE_C 6
#define SDL_SCANCODE_D 7
#define SDL_SCANCODE_S 22
#define SDL_SCANCODE_V 25
#define SDL_SCANCODE_X 27
#define SDL_SCANCODE_RETURN 40
#define SDL_SCANCODE_ESCAPE 41
#define SDL_SCANCODE_SPACE 44
#define SDL_SCANCODE_RIGHT 79
#define SDL_SCANCODE_LEFT 80
#define SDL_SCANCODE_DOWN 81
#define SDL_SCANCODE_UP 82
#define SDL_SCANCODE_LCTRL 224
#define SDL_SCANCODE_LSHIFT 225
#define SDL_SCANCODE_LALT 226
#define SDL_SCANCODE_COUNT 512
#endif

#define KEY2JOY_JOYS     8
#define KEY2JOY_BUTTONS  16
#define KEY2JOY_AXES     8
#define KEY2JOY_KEYS     4
#define KEY2JOY_BINDS    48
#define KEY2JOY_NAME     24

typedef struct Key2JoyBind
{
    char         name[ KEY2JOY_NAME ];
    SDL_Scancode keys[ KEY2JOY_KEYS ];
    int          nkeys;
} Key2JoyBind;

typedef struct Key2JoyPad
{
    int  defined;
    char button[ KEY2JOY_BUTTONS ][ KEY2JOY_NAME ];
    int  nbuttons;
    char axis[ KEY2JOY_AXES ][ KEY2JOY_NAME ];
    int  naxes;
} Key2JoyPad;

static Key2JoyBind key2joy_bind[ KEY2JOY_BINDS ];
static int key2joy_nbinds;
static Key2JoyPad key2joy_pad[ KEY2JOY_JOYS ];
static int key2joy_key_on;
static int key2joy_dead = -1;
static int key2joy_attempted;

static void copy_name( char * dst, const char * src )
{
    int i;

    for ( i = 0; i < KEY2JOY_NAME - 1 && src[ i ]; i++ )
    {
        char c = src[ i ];
        if ( c >= 'A' && c <= 'Z' )
            c = ( char )( c + 32 );
        dst[ i ] = c;
    }
    dst[ i ] = 0;
}

static int name_eq( const char * a, const char * b )
{
    int i;

    for ( i = 0; i < KEY2JOY_NAME; i++ )
    {
        char ca = a[ i ];
        char cb = b[ i ];
        if ( ca >= 'A' && ca <= 'Z' )
            ca = ( char )( ca + 32 );
        if ( cb >= 'A' && cb <= 'Z' )
            cb = ( char )( cb + 32 );
        if ( ca != cb )
            return 0;
        if ( ca == 0 )
            return 1;
    }
    return 1;
}

static char * trim( char * s )
{
    char * end;

    while ( *s == ' ' || *s == '\t' )
        s++;
    end = s + strlen( s );
    while ( end > s && ( end[ -1 ] == ' ' || end[ -1 ] == '\t' ||
                         end[ -1 ] == '\r' || end[ -1 ] == '\n' ) )
        *--end = 0;
    return s;
}

static SDL_Scancode key_from_token( const char * token )
{
    static const struct
    {
        const char * name;
        SDL_Scancode sc;
    } alias[] =
    {
        { "a", SDL_SCANCODE_A },
        { "b", SDL_SCANCODE_B },
        { "c", SDL_SCANCODE_C },
        { "d", SDL_SCANCODE_D },
        { "s", SDL_SCANCODE_S },
        { "v", SDL_SCANCODE_V },
        { "x", SDL_SCANCODE_X },
        { "space", SDL_SCANCODE_SPACE },
        { "lctrl", SDL_SCANCODE_LCTRL },
        { "ctrl", SDL_SCANCODE_LCTRL },
        { "lalt", SDL_SCANCODE_LALT },
        { "alt", SDL_SCANCODE_LALT },
        { "lshift", SDL_SCANCODE_LSHIFT },
        { "shift", SDL_SCANCODE_LSHIFT },
        { "return", SDL_SCANCODE_RETURN },
        { "enter", SDL_SCANCODE_RETURN },
        { "escape", SDL_SCANCODE_ESCAPE },
        { "esc", SDL_SCANCODE_ESCAPE },
        { "up", SDL_SCANCODE_UP },
        { "down", SDL_SCANCODE_DOWN },
        { "left", SDL_SCANCODE_LEFT },
        { "right", SDL_SCANCODE_RIGHT }
    };
    int i;

    for ( i = 0; i < ( int )( sizeof( alias ) / sizeof( alias[ 0 ] ) ); i++ )
    {
        if ( name_eq( token, alias[ i ].name ) )
            return alias[ i ].sc;
    }
#ifndef KEY2JOY_TEST
    {
        SDL_Scancode sc = SDL_GetScancodeFromName( token );
        if ( sc != SDL_SCANCODE_UNKNOWN )
            return sc;
    }
#endif
    return SDL_SCANCODE_UNKNOWN;
}

static Key2JoyBind * bind_slot( const char * name )
{
    int i;

    for ( i = 0; i < key2joy_nbinds; i++ )
    {
        if ( name_eq( key2joy_bind[ i ].name, name ) )
        {
            key2joy_bind[ i ].nkeys = 0;
            return &key2joy_bind[ i ];
        }
    }
    if ( key2joy_nbinds >= KEY2JOY_BINDS )
        return NULL;
    copy_name( key2joy_bind[ key2joy_nbinds ].name, name );
    key2joy_bind[ key2joy_nbinds ].nkeys = 0;
    return &key2joy_bind[ key2joy_nbinds++ ];
}

static int parse_int( const char * s, int * out )
{
    int value = 0;

    if ( !s || *s < '0' || *s > '9' )
        return 0;
    while ( *s >= '0' && *s <= '9' )
    {
        value = value * 10 + ( *s - '0' );
        s++;
    }
    if ( *s != 0 )
        return 0;
    *out = value;
    return 1;
}

static void apply_key_line( char * name, char * rhs )
{
    Key2JoyBind * bind;
    int value;

    if ( name_eq( name, "deadzone" ) )
    {
        if ( !parse_int( rhs, &value ) || value > 127 )
        {
            fprintf( stderr, "bgdi: key2joy ignore deadzone %s\n", rhs );
            return;
        }
        key2joy_dead = value;
        return;
    }

    bind = bind_slot( name );
    if ( !bind )
    {
        fprintf( stderr, "bgdi: key2joy too many keys\n" );
        return;
    }
    key2joy_key_on = 1;
    while ( *rhs )
    {
        char * next;
        SDL_Scancode sc;

        while ( *rhs == ' ' || *rhs == '\t' || *rhs == ',' )
            rhs++;
        if ( *rhs == 0 )
            break;
        next = rhs;
        while ( *next && *next != ' ' && *next != '\t' && *next != ',' )
            next++;
        if ( *next )
            *next++ = 0;
        sc = key_from_token( rhs );
        if ( sc == SDL_SCANCODE_UNKNOWN )
            fprintf( stderr, "bgdi: key2joy unknown key %s\n", rhs );
        else if ( bind->nkeys < KEY2JOY_KEYS )
            bind->keys[ bind->nkeys++ ] = sc;
        rhs = next;
    }
}

static void apply_joy_line( Key2JoyPad * pad, char * name, char * rhs )
{
    int index = 0;
    int axis = 0;

    if ( strncmp( name, "axis.", 5 ) == 0 )
    {
        axis = 1;
        name += 5;
    }
    if ( !parse_int( name, &index ) )
    {
        fprintf( stderr, "bgdi: key2joy ignore joy slot %s\n", name );
        return;
    }
    if ( axis )
    {
        if ( index < 0 || index >= KEY2JOY_AXES )
            return;
        copy_name( pad->axis[ index ], rhs );
        if ( index + 1 > pad->naxes )
            pad->naxes = index + 1;
        return;
    }
    if ( index < 0 || index >= KEY2JOY_BUTTONS )
        return;
    copy_name( pad->button[ index ], rhs );
    if ( index + 1 > pad->nbuttons )
        pad->nbuttons = index + 1;
}

static int section_joy( const char * name, int * joy )
{
    char folded[ KEY2JOY_NAME ];
    int n = 0;

    copy_name( folded, name );
    if ( name_eq( folded, "joy" ) )
    {
        *joy = 0;
        return 1;
    }
    if ( strncmp( folded, "joy.", 4 ) != 0 )
        return 0;
    if ( !parse_int( folded + 4, &n ) || n < 0 || n >= KEY2JOY_JOYS )
        return 0;
    *joy = n;
    return 1;
}

int key2joy_load_file( const char * path )
{
    FILE * fp;
    char line[ 256 ];
    int section = 0;
    int joy = 0;

    fp = fopen( path, "r" );
    if ( !fp )
        return 0;

    fprintf( stderr, "bgdi: key2joy %s\n", path );
    while ( fgets( line, ( int ) sizeof( line ), fp ) )
    {
        char * text = trim( line );
        char * eq;
        char * name;

        if ( text[ 0 ] == 0 || text[ 0 ] == '#' )
            continue;
        if ( text[ 0 ] == '[' )
        {
            char * end = strchr( text, ']' );
            section = 0;
            joy = 0;
            if ( !end )
                continue;
            *end = 0;
            name = trim( text + 1 );
            if ( name_eq( name, "key" ) )
                section = 1;
            else if ( section_joy( name, &joy ) )
            {
                section = 2;
                key2joy_pad[ joy ].defined = 1;
            }
            else
                fprintf( stderr, "bgdi: key2joy unknown section %s\n", name );
            continue;
        }
        eq = strchr( text, '=' );
        if ( !eq )
            continue;
        *eq = 0;
        name = trim( text );
        if ( section == 2 )
            apply_joy_line( &key2joy_pad[ joy ], name, trim( eq + 1 ) );
        else
            apply_key_line( name, trim( eq + 1 ) );
    }
    fclose( fp );
    return 1;
}

static const char * const * paths_for( const char * platform )
{
    static const char * ps4[] = {
        "/mnt/usb0/" BGD_PACKAGE_DIR "/key2joy.cfg",
        "/data/" BGD_PACKAGE_DIR "/key2joy.cfg",
        "/app0/key2joy.cfg",
        "key2joy.cfg",
        NULL
    };
    static const char * ps5[] = {
        "/mnt/usb0/" BGD_PACKAGE_DIR "/key2joy.cfg",
        "/data/" BGD_PACKAGE_DIR "/key2joy.cfg",
        "/user/homebrew/" BGD_PACKAGE_DIR "/key2joy.cfg",
        "/app0/key2joy.cfg",
        "key2joy.cfg",
        NULL
    };
    static const char * ps3[] = {
        "/dev_usb000/" BGD_PACKAGE_DIR "/key2joy.cfg",
        "/dev_hdd0/tmp/" BGD_PACKAGE_DIR "/key2joy.cfg",
        "/dev_hdd0/game/BGD300001/USRDIR/key2joy.cfg",
        "key2joy.cfg",
        NULL
    };
    static const char * ps2[] = {
        "mass:" BGD_PACKAGE_DIR "/key2joy.cfg",
        "host:" BGD_PACKAGE_DIR "/key2joy.cfg",
        "key2joy.cfg",
        NULL
    };
    static const char * vita[] = {
        "ux0:/data/" BGD_PACKAGE_DIR "/key2joy.cfg",
        "key2joy.cfg",
        NULL
    };
    static const char * wii[] = {
        "sd:/apps/" BGD_PACKAGE_DIR "/key2joy.cfg",
        "key2joy.cfg",
        NULL
    };
    static const char * xbox[] = {
        "D:\\" BGD_PACKAGE_DIR "\\key2joy.cfg",
        "E:\\" BGD_PACKAGE_DIR "\\key2joy.cfg",
        "key2joy.cfg",
        NULL
    };
    static const char * xbox360[] = {
        "game:\\" BGD_PACKAGE_DIR "\\key2joy.cfg",
        "key2joy.cfg",
        NULL
    };
    static const char * zeebo[] = {
        "key2joy.cfg",
        NULL
    };
    static const char * ios[] = {
        "key2joy.cfg",
        NULL
    };
    static const char * tvos[] = {
        "key2joy.cfg",
        NULL
    };
    static const char * sw[] = {
        "sdmc:/switch/" BGD_PACKAGE_DIR "/key2joy.cfg",
        "romfs:/key2joy.cfg",
        "key2joy.cfg",
        NULL
    };
    static const char * none[] = { NULL };

    if ( name_eq( platform, "ps4" ) ) return ps4;
    if ( name_eq( platform, "ps5" ) ) return ps5;
    if ( name_eq( platform, "ps3" ) ) return ps3;
    if ( name_eq( platform, "ps2" ) ) return ps2;
    if ( name_eq( platform, "vita" ) ) return vita;
    if ( name_eq( platform, "wii" ) ) return wii;
    if ( name_eq( platform, "xbox" ) ) return xbox;
    if ( name_eq( platform, "xbox360" ) ) return xbox360;
    if ( name_eq( platform, "zeebo" ) ) return zeebo;
    if ( name_eq( platform, "ios" ) ) return ios;
    if ( name_eq( platform, "tvos" ) ) return tvos;
    if ( name_eq( platform, "switch" ) ) return sw;
    return none;
}

int key2joy_load_platform( const char * platform )
{
    const char * const * paths;
    int i;

    if ( key2joy_attempted )
        return key2joy_key_on || key2joy_pad[ 0 ].defined;
    key2joy_attempted = 1;
    if ( !platform )
        return 0;
    paths = paths_for( platform );
    for ( i = 0; paths[ i ]; i++ )
    {
        if ( key2joy_load_file( paths[ i ] ) )
            return 1;
    }
    return 0;
}

void key2joy_reset( void )
{
    memset( key2joy_bind, 0, sizeof( key2joy_bind ) );
    memset( key2joy_pad, 0, sizeof( key2joy_pad ) );
    key2joy_nbinds = 0;
    key2joy_key_on = 0;
    key2joy_dead = -1;
    key2joy_attempted = 0;
}

int key2joy_has_key( void )
{
    return key2joy_key_on;
}

int key2joy_joy_defined( int joy )
{
    if ( joy < 0 || joy >= KEY2JOY_JOYS )
        return 0;
    return key2joy_pad[ joy ].defined;
}

int key2joy_deadzone( void )
{
    return key2joy_dead;
}

void key2joy_press( const char * name, bool * keystate )
{
    int i, k;

    if ( !name || !keystate )
        return;
    for ( i = 0; i < key2joy_nbinds; i++ )
    {
        if ( !name_eq( key2joy_bind[ i ].name, name ) )
            continue;
        for ( k = 0; k < key2joy_bind[ i ].nkeys; k++ )
        {
            SDL_Scancode sc = key2joy_bind[ i ].keys[ k ];
            if ( sc > 0 && sc < SDL_SCANCODE_COUNT )
                keystate[ sc ] = true;
        }
        return;
    }
}

const char * key2joy_joy_button( int joy, int button )
{
    if ( !key2joy_joy_defined( joy ) || button < 0 || button >= KEY2JOY_BUTTONS )
        return NULL;
    if ( key2joy_pad[ joy ].button[ button ][ 0 ] == 0 )
        return NULL;
    return key2joy_pad[ joy ].button[ button ];
}

const char * key2joy_joy_axis( int joy, int axis )
{
    if ( !key2joy_joy_defined( joy ) || axis < 0 || axis >= KEY2JOY_AXES )
        return NULL;
    if ( key2joy_pad[ joy ].axis[ axis ][ 0 ] == 0 )
        return NULL;
    return key2joy_pad[ joy ].axis[ axis ];
}

int key2joy_joy_buttons( int joy )
{
    if ( !key2joy_joy_defined( joy ) )
        return 0;
    return key2joy_pad[ joy ].nbuttons;
}

int key2joy_joy_axes( int joy )
{
    if ( !key2joy_joy_defined( joy ) )
        return 0;
    return key2joy_pad[ joy ].naxes;
}

#ifdef KEY2JOY_TEST
#include <stdlib.h>
int main( void )
{
    bool keys[ SDL_SCANCODE_COUNT ];
    const char * path = "key2joy_test.cfg";
    FILE * fp = fopen( path, "w" );
    int fails = 0;

    fputs( "[key]\ncross = c a lctrl\nr1 =\ndeadzone = 40\n[joy]\n0 = cross\n1 = circle\naxis.0 = lstick.x\n[joy.1]\n0 = square\n", fp );
    fclose( fp );
    if ( !key2joy_load_file( path ) )
        return 1;
    memset( keys, 0, sizeof( keys ) );
    key2joy_press( "cross", keys );
    if ( !keys[ SDL_SCANCODE_C ] || !keys[ SDL_SCANCODE_A ] || !keys[ SDL_SCANCODE_LCTRL ] )
        fails++;
    memset( keys, 0, sizeof( keys ) );
    key2joy_press( "r1", keys );
    if ( keys[ SDL_SCANCODE_C ] )
        fails++;
    if ( key2joy_deadzone() != 40 )
        fails++;
    if ( !key2joy_joy_defined( 0 ) || !key2joy_joy_defined( 1 ) )
        fails++;
    if ( !name_eq( key2joy_joy_button( 0, 0 ), "cross" ) )
        fails++;
    if ( !name_eq( key2joy_joy_button( 1, 0 ), "square" ) )
        fails++;
    if ( !name_eq( key2joy_joy_axis( 0, 0 ), "lstick.x" ) )
        fails++;
    if ( key2joy_joy_buttons( 0 ) != 2 || key2joy_joy_axes( 0 ) != 1 )
        fails++;
    remove( path );
    if ( fails )
    {
        fprintf( stderr, "key2joy test failed %d\n", fails );
        return 1;
    }
    return 0;
}
#endif
