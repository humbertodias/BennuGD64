#include <stdint.h>
#include <string.h>

#include <SDL3/SDL.h>
#include <loadfile.h>
#include <sifrpc.h>
#include <libpad.h>

#include "key2joy.h"
#include "libkey_ps2.h"

void gr_stats_toggle( void ) __attribute__((weak));

extern const bool * keystate;

#define PAD_DIGITAL_IDLE  0x00
#define PAD_THRESH_LO     64
#define PAD_THRESH_HI     192

static bool ps2_keystate[ SDL_SCANCODE_COUNT ];
static char pad_buf[ 2 ][ 256 ] __attribute__( ( aligned( 64 ) ) );
static int pad_ready;
static int pad_wait;
static int last_paddata;

static void ps2_press( const char * name )
{
    key2joy_press( name, ps2_keystate );
}

static uint32_t ps2_read_port( int port )
{
    struct padButtonStatus btn;
    int state;
    uint32_t paddata;
    uint8_t lx, ly;

    state = padGetState( port, 0 );
    if ( state != PAD_STATE_STABLE && state != PAD_STATE_FINDCTP1 )
        return 0;
    if ( padRead( port, 0, &btn ) == 0 )
        return 0;
    paddata = 0xffff ^ btn.btns;
    lx = btn.ljoy_h;
    ly = btn.ljoy_v;
    if ( !( lx == PAD_DIGITAL_IDLE && ly == PAD_DIGITAL_IDLE ) )
    {
        if ( ly < PAD_THRESH_LO ) paddata |= PAD_UP;
        if ( ly > PAD_THRESH_HI ) paddata |= PAD_DOWN;
        if ( lx < PAD_THRESH_LO ) paddata |= PAD_LEFT;
        if ( lx > PAD_THRESH_HI ) paddata |= PAD_RIGHT;
    }
    return paddata;
}

static void apply_pad( uint32_t paddata )
{
    if ( paddata & PAD_UP )    ps2_press( "up" );
    if ( paddata & PAD_DOWN )  ps2_press( "down" );
    if ( paddata & PAD_LEFT )  ps2_press( "left" );
    if ( paddata & PAD_RIGHT ) ps2_press( "right" );

    if ( paddata & PAD_CROSS )
        ps2_press( "cross" );
    if ( paddata & PAD_R1 )
        ps2_press( "r1" );
    if ( paddata & PAD_CIRCLE )
        ps2_press( "circle" );
    if ( paddata & PAD_R2 )
        ps2_press( "r2" );
    if ( paddata & PAD_SQUARE )
        ps2_press( "square" );
    if ( paddata & PAD_L1 )
        ps2_press( "l1" );
    if ( paddata & PAD_TRIANGLE )
        ps2_press( "triangle" );
    if ( paddata & PAD_L2 )
        ps2_press( "l2" );

    if ( paddata & PAD_START )  ps2_press( "options" );
    if ( paddata & PAD_SELECT ) ps2_press( "touch" );
}

void libkey_ps2_after_events( void )
{
    uint32_t paddata;
    uint32_t second;

    keystate = ps2_keystate;

    if ( !pad_ready )
    {
        if ( !SDL_WasInit( SDL_INIT_VIDEO ) )
            return;

        if ( pad_wait < 8 )
        {
            pad_wait++;
            return;
        }

        SifLoadModule( "rom0:SIO2MAN", 0, NULL );
        SifLoadModule( "rom0:PADMAN", 0, NULL );
        padInit( 0 );
        key2joy_load_platform( "ps2" );
        if ( padPortOpen( 0, 0, pad_buf[ 0 ] ) )
        {
            padPortOpen( 1, 0, pad_buf[ 1 ] );
            pad_ready = 1;
        }
        return;
    }

    memset( ps2_keystate, 0, sizeof( ps2_keystate ) );
    key2joy_load_platform( "ps2" );

    paddata = ps2_read_port( 0 );
    second = ps2_read_port( 1 );

    /* Select+L1+R1 on port 0: FPS/mem overlay. Strip it so Select is not Escape. */
    if ( ( paddata & ( PAD_SELECT | PAD_L1 | PAD_R1 ) ) == ( PAD_SELECT | PAD_L1 | PAD_R1 ) )
    {
        if ( gr_stats_toggle &&
             ( last_paddata & ( PAD_SELECT | PAD_L1 | PAD_R1 ) ) != ( PAD_SELECT | PAD_L1 | PAD_R1 ) )
            gr_stats_toggle();
        paddata &= ~( PAD_SELECT | PAD_L1 | PAD_R1 );
    }

    last_paddata = ( int ) paddata;
    apply_pad( paddata );
    apply_pad( second );
}

int libkey_ps2_scan_code( int *ascii )
{
    if ( ascii )
        *ascii = 0;

    if ( last_paddata & PAD_START )
    {
        if ( ascii ) *ascii = 13;
        return 28;
    }
    if ( last_paddata & PAD_UP )    return 72;
    if ( last_paddata & PAD_DOWN )  return 80;
    if ( last_paddata & PAD_LEFT )  return 75;
    if ( last_paddata & PAD_RIGHT ) return 77;
    if ( last_paddata & ( PAD_CROSS | PAD_R1 ) )
    {
        if ( ascii ) *ascii = 'c';
        return 46;
    }
    if ( last_paddata & ( PAD_CIRCLE | PAD_R2 ) )
    {
        if ( ascii ) *ascii = 'v';
        return 47;
    }
    if ( last_paddata & ( PAD_SQUARE | PAD_L1 ) )
    {
        if ( ascii ) *ascii = 'x';
        return 45;
    }
    if ( last_paddata & ( PAD_TRIANGLE | PAD_L2 ) )
    {
        if ( ascii ) *ascii = 'b';
        return 48;
    }
    return 0;
}
