/*
 * Nintendo Switch pad via SDL. JOY_* follows key2joy.cfg.
 * Button names match face position, not the printed letter:
 *   cross B, circle A, square Y, triangle X, touch Minus, options Plus.
 */

#include <stdio.h>

#include <SDL3/SDL.h>

#include "key2joy.h"
#include "libjoy_switch.h"

void libjoy_switch_pump( void )
{
    key2joy_load_platform( "switch" );
    if ( SDL_WasInit( SDL_INIT_JOYSTICK ) )
        SDL_UpdateJoysticks();
}

void libjoy_switch_module_initialize( void )
{
    int i;
    int count = 0;
    SDL_JoystickID * ids;

    if ( !SDL_WasInit( SDL_INIT_JOYSTICK ) )
    {
        SDL_InitSubSystem( SDL_INIT_JOYSTICK );
        SDL_SetJoystickEventsEnabled( true );
    }

    SDL_UpdateJoysticks();
    ids = SDL_GetJoysticks( &count );
    _max_joys = 0;
    if ( !ids )
        return;

    _max_joys = count;
    if ( _max_joys > MAX_JOYS )
        _max_joys = MAX_JOYS;

    for ( i = 0; i < _max_joys; i++ )
    {
        _joystick_ids[ i ] = ids[ i ];
        _joysticks[ i ] = SDL_OpenJoystick( ids[ i ] );
        if ( !_joysticks[ i ] )
            printf( "[JOY] Failed to open joystick '%i'\n", i );
        libjoy_remember_name( i );
    }
    SDL_free( ids );
    libjoy_switch_pump();
}

void libjoy_switch_module_finalize( void )
{
    int i;

    for ( i = 0; i < _max_joys; i++ )
    {
        if ( _joysticks[ i ] )
            SDL_CloseJoystick( _joysticks[ i ] );
        _joysticks[ i ] = NULL;
    }
    _max_joys = 0;
    if ( SDL_WasInit( SDL_INIT_JOYSTICK ) )
        SDL_QuitSubSystem( SDL_INIT_JOYSTICK );
}

int libjoy_switch_num( void )
{
    int i, n = 0;

    for ( i = 0; i < _max_joys && i < MAX_JOYS; i++ )
        if ( _joysticks[ i ] )
            n = i + 1;
    return n;
}

const char * libjoy_switch_name( int joy )
{
    if ( !libjoy_switch_open( joy ) )
        return "";
    if ( _joystick_names[ joy ][ 0 ] )
        return _joystick_names[ joy ];
    return "Switch";
}

int libjoy_switch_buttons( int joy )
{
    if ( !libjoy_switch_open( joy ) || !key2joy_joy_defined( joy ) )
        return 0;
    return key2joy_joy_buttons( joy );
}

int libjoy_switch_axes( int joy )
{
    if ( !libjoy_switch_open( joy ) || !key2joy_joy_defined( joy ) )
        return 0;
    return key2joy_joy_axes( joy );
}

int libjoy_switch_hats( int joy )
{
    return libjoy_switch_open( joy ) ? 1 : 0;
}

int libjoy_switch_get_button( int joy, int button )
{
    if ( !libjoy_switch_open( joy ) || !key2joy_joy_defined( joy ) )
        return 0;
    return libjoy_switch_held( joy, key2joy_joy_button( joy, button ) );
}

int libjoy_switch_get_position( int joy, int axis )
{
    const char * name;

    if ( !libjoy_switch_open( joy ) || !key2joy_joy_defined( joy ) )
        return 0;
    name = key2joy_joy_axis( joy, axis );
    if ( libjoy_switch_name_eq( name, "lstick.x" ) ) return libjoy_switch_axis_value( joy, 0 );
    if ( libjoy_switch_name_eq( name, "lstick.y" ) ) return libjoy_switch_axis_value( joy, 1 );
    if ( libjoy_switch_name_eq( name, "rstick.x" ) ) return libjoy_switch_axis_value( joy, 2 );
    if ( libjoy_switch_name_eq( name, "rstick.y" ) ) return libjoy_switch_axis_value( joy, 3 );
    return 0;
}

int libjoy_switch_get_hat( int joy, int hat )
{
    int value = SDL_HAT_CENTERED;

    if ( !libjoy_switch_open( joy ) || hat != 0 )
        return value;
    if ( libjoy_switch_held( joy, "up" ) ) value |= SDL_HAT_UP;
    if ( libjoy_switch_held( joy, "down" ) ) value |= SDL_HAT_DOWN;
    if ( libjoy_switch_held( joy, "left" ) ) value |= SDL_HAT_LEFT;
    if ( libjoy_switch_held( joy, "right" ) ) value |= SDL_HAT_RIGHT;
    return value;
}

int libjoy_switch_get_accel( int joy, int * x, int * y, int * z )
{
    ( void ) joy;
    ( void ) x;
    ( void ) y;
    ( void ) z;
    return -1;
}
