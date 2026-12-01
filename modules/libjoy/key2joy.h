#ifndef __KEY2JOY_H
#define __KEY2JOY_H

#include <stdbool.h>

#ifndef KEY2JOY_TEST
#include <SDL3/SDL.h>
#endif

/* key2joy.cfg next to the game data. With no file, the pad does not feed key() or JOY_*.
 * [key] replaces key() bindings. [joy] is controller 0. [joy.N] is controller N.
 * The same [key] list applies to every connected controller. */

int         key2joy_load_platform( const char * platform );
int         key2joy_load_file( const char * path );
void        key2joy_reset( void );

int         key2joy_has_key( void );
int         key2joy_joy_defined( int joy );
int         key2joy_deadzone( void );

void        key2joy_press( const char * name, bool * keystate );
const char * key2joy_joy_button( int joy, int button );
const char * key2joy_joy_axis( int joy, int axis );
int         key2joy_joy_buttons( int joy );
int         key2joy_joy_axes( int joy );

#endif
