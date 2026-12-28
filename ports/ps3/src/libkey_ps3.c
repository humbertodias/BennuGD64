/*
 * PlayStation 3 DualShock + USB keyboard → Bennu key(). Compiled only
 * into the ps3-ppu build.
 *
 * SoRR menus use key(_up)/key(_enter). In-game P1 keyboard layout is
 * arrows plus X/C/V/B (and Ctrl/Alt/Space). SDL on PS3 often only
 * reports arrows and Enter; the rest comes from ioPad / ioKb.
 *
 *   D-pad / left stick  → arrows
 *   Cross / R1          → C + Ctrl
 *   Circle / R2         → V + Alt
 *   Square / L1         → X + Space
 *   Triangle / L2       → B
 *   START               → Enter
 *   SELECT              → Escape
 *
 * USB keyboard: ioKb RAW HID codes (same numbering as SDL scancodes).
 * Phantom SDL Escape is cleared (hello.prg).
 *
 * Joystick (JOY_*): SDL pad as joy 0. OS_LINUX in misc_ps3.c makes
 * SoRR use that pad as P1 when joystick mode is on.
 */

#include <string.h>

#include <io/kb.h>
#include <io/pad.h>
#include <SDL3/SDL.h>

#include "key2joy.h"
#include "libkey_ps3.h"

extern const bool * keystate;

#define PS3_ANA_CENTER  0x80
#define PS3_ANA_DEAD    0x40

static int ps3_deadzone( void )
{
    int dead = key2joy_deadzone();
    return dead >= 0 ? dead : PS3_ANA_DEAD;
}

static bool ps3_keystate[ SDL_SCANCODE_COUNT ];
static padData ps3_last_pad;
static int ps3_have_pad;
static int ps3_kb_ok;

static void set_sc( SDL_Scancode sc )
{
    if ( sc > 0 && sc < SDL_SCANCODE_COUNT )
        ps3_keystate[ sc ] = true;
}

static void press( const char * name )
{
    key2joy_press( name, ps3_keystate );
}

static void apply_pad( const padData * pad )
{
    unsigned ana_x, ana_y;

    if ( pad->BTN_UP )
        press( "up" );
    if ( pad->BTN_DOWN )
        press( "down" );
    if ( pad->BTN_LEFT )
        press( "left" );
    if ( pad->BTN_RIGHT )
        press( "right" );

    ana_x = ( unsigned ) pad->ANA_L_H & 0xFF;
    ana_y = ( unsigned ) pad->ANA_L_V & 0xFF;
    if ( ana_x && ana_x < ( unsigned )( PS3_ANA_CENTER - ps3_deadzone() ) )
        press( "lstick.left" );
    if ( ana_x > ( unsigned )( PS3_ANA_CENTER + ps3_deadzone() ) )
        press( "lstick.right" );
    if ( ana_y && ana_y < ( unsigned )( PS3_ANA_CENTER - ps3_deadzone() ) )
        press( "lstick.up" );
    if ( ana_y > ( unsigned )( PS3_ANA_CENTER + ps3_deadzone() ) )
        press( "lstick.down" );

    if ( pad->BTN_CROSS )
        press( "cross" );
    if ( pad->BTN_R1 )
        press( "r1" );
    if ( pad->BTN_CIRCLE )
        press( "circle" );
    if ( pad->BTN_R2 )
        press( "r2" );
    if ( pad->BTN_SQUARE )
        press( "square" );
    if ( pad->BTN_L1 )
        press( "l1" );
    if ( pad->BTN_TRIANGLE )
        press( "triangle" );
    if ( pad->BTN_L2 )
        press( "l2" );

    if ( pad->BTN_START )
        press( "options" );
    if ( pad->BTN_SELECT )
        press( "touch" );
}

static void apply_kb( const KbData * kb )
{
    int i;
    u16 raw;

    if ( kb->mkey._KbMkeyU._KbMkeyS.l_ctrl || kb->mkey._KbMkeyU._KbMkeyS.r_ctrl )
        set_sc( SDL_SCANCODE_LCTRL );
    if ( kb->mkey._KbMkeyU._KbMkeyS.l_alt || kb->mkey._KbMkeyU._KbMkeyS.r_alt )
        set_sc( SDL_SCANCODE_LALT );
    if ( kb->mkey._KbMkeyU._KbMkeyS.l_shift || kb->mkey._KbMkeyU._KbMkeyS.r_shift )
        set_sc( SDL_SCANCODE_LSHIFT );

    for ( i = 0; i < kb->nb_keycode && i < MAX_KEYCODES; i++ )
    {
        raw = ( u16 )( kb->keycode[i] & ~( KB_RAWDAT | KB_KEYPAD ) );
        if ( raw <= 3 )
            continue;
        set_sc( ( SDL_Scancode ) raw );
    }
}

void libkey_ps3_after_init( SDL_Window * window )
{
    ( void ) window;
    ioPadInit( 7 );
    memset( &ps3_last_pad, 0, sizeof( ps3_last_pad ) );
    ps3_have_pad = 0;
    ps3_kb_ok = 0;
    if ( ioKbInit( 1 ) == 0 )
    {
        ioKbSetCodeType( 0, KB_CODETYPE_RAW );
        ioKbSetReadMode( 0, KB_RMODE_PACKET );
        ps3_kb_ok = 1;
    }
    libkey_ps3_after_events();
}

void libkey_ps3_after_events( void )
{
    const bool * sdl;
    int n = 0, copy;
    padInfo info;
    padData pad;
    KbInfo kbinfo;
    KbData kb;

    sdl = SDL_GetKeyboardState( &n );
    copy = n;
    if ( copy > SDL_SCANCODE_COUNT )
        copy = SDL_SCANCODE_COUNT;
    memset( ps3_keystate, 0, sizeof( ps3_keystate ) );
    if ( sdl && copy > 0 )
        memcpy( ps3_keystate, sdl, ( size_t ) copy * sizeof( bool ) );

    ps3_keystate[ SDL_SCANCODE_ESCAPE ] = false;
    key2joy_load_platform( "ps3" );

    if ( ps3_kb_ok )
    {
        memset( &kbinfo, 0, sizeof( kbinfo ) );
        memset( &kb, 0, sizeof( kb ) );
        ioKbGetInfo( &kbinfo );
        if ( kbinfo.status[0] && ioKbRead( 0, &kb ) == 0 )
            apply_kb( &kb );
    }

    memset( &info, 0, sizeof( info ) );
    ioPadGetInfo( &info );
    for ( n = 0; n < 7; n++ )
    {
        if ( !info.status[ n ] )
            continue;
        memset( &pad, 0, sizeof( pad ) );
        ioPadGetData( n, &pad );
        /* ioPadGetData only fills when the state changes; keep the last held. */
        if ( n == 0 )
        {
            if ( pad.len )
            {
                ps3_last_pad = pad;
                ps3_have_pad = 1;
            }
            else if ( ps3_have_pad )
                pad = ps3_last_pad;
        }
        else if ( !pad.len )
            continue;
        apply_pad( &pad );
    }

    keystate = ps3_keystate;
}
