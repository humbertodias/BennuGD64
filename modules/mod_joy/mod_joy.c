/*
 *  Copyright © 2006-2013 SplinterGU (Fenix/Bennugd)
 *  Copyright © 2002-2006 Fenix Team (Fenix)
 *  Copyright © 1999-2002 José Luis Cebrián Pagüe (Fenix)
 *
 *  This file is part of Bennu - Game Development
 *
 *  This software is provided 'as-is', without any express or implied
 *  warranty. In no event will the authors be held liable for any damages
 *  arising from the use of this software.
 *
 *  Permission is granted to anyone to use this software for any purpose,
 *  including commercial applications, and to alter it and redistribute it
 *  freely, subject to the following restrictions:
 *
 *     1. The origin of this software must not be misrepresented; you must not
 *     claim that you wrote the original software. If you use this software
 *     in a product, an acknowledgment in the product documentation would be
 *     appreciated but is not required.
 *
 *     2. Altered source versions must be plainly marked as such, and must not be
 *     misrepresented as being the original software.
 *
 *     3. This notice may not be removed or altered from any source
 *     distribution.
 *
 */

/* --------------------------------------------------------------------------- */
/* Thanks Sandman for suggest on openjoys at initialization time               */
/* --------------------------------------------------------------------------- */
/* Credits SplinterGU/Sandman 2007-2009                                        */
/* --------------------------------------------------------------------------- */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* --------------------------------------------------------------------------- */

#include "bgddl.h"
#include "bgdrtm.h"

#include "libjoy.h"

/* --------------------------------------------------------------------------- */
/**
 * @brief The number of joysticks present.
 * @return Number of joysticks, 0 if there are none
 */
static int modjoy_num( INSTANCE * my, intptr_t * params )
{
    return ( libjoy_num() );
}

/* --------------------------------------------------------------------------- */
/**
 * @brief The name of a joystick.
 * @param joy Number of the joystick, from 0
 * @return The name; an empty string if the joystick does not exist or has no name
 */
static int modjoy_name( INSTANCE * my, intptr_t * params )
{
    return ( libjoy_name( params[0] ) );
}

/* --------------------------------------------------------------------------- */
/**
 * @brief Selects the joystick that the functions without a joystick number read.
 * @param joy Number of the joystick, from 0; it is not checked
 * @return The number given
 */
static int modjoy_select( INSTANCE * my, intptr_t * params )
{
    return ( libjoy_select( params[0] ) );
}

/* --------------------------------------------------------------------------- */
/**
 * @brief The number of buttons of the selected joystick.
 * @return Number of buttons, 0 if no valid joystick is selected
 */
static int modjoy_buttons( INSTANCE * my, intptr_t * params )
{
    return ( libjoy_buttons() ) ;
}

/* --------------------------------------------------------------------------- */
/**
 * @brief The number of axes of the selected joystick.
 * @return Number of axes, 0 if no valid joystick is selected
 */
static int modjoy_axes( INSTANCE * my, intptr_t * params )
{
    return ( libjoy_axes() ) ;
}

/* --------------------------------------------------------------------------- */
/**
 * @brief Whether a button of the selected joystick is pressed.
 * @param button Number of the button, from 0
 * @return 1 if pressed, 0 if not, if no valid joystick is selected or if the button does not exist
 */
static int modjoy_get_button( INSTANCE * my, intptr_t * params )
{
    return ( libjoy_get_button( params[0] ) ) ;
}

/* --------------------------------------------------------------------------- */
/**
 * @brief The position of an axis of the selected joystick.
 * @param axis Number of the axis, from 0
 * @return Position, from -32768 to 32767; 0 if no valid joystick is selected or if the axis does not exist
 */
static int modjoy_get_position( INSTANCE * my, intptr_t * params )
{
    return ( libjoy_get_position( params[0] ) ) ;
}

/* --------------------------------------------------------------------------- */
/**
 * @brief The number of POV hats of the selected joystick.
 * @return Number of hats, 0 if no valid joystick is selected
 */
static int modjoy_hats( INSTANCE * my, intptr_t * params )
{
    return ( libjoy_hats() ) ;
}

/* --------------------------------------------------------------------------- */
/**
 * @brief The number of trackballs of the selected joystick.
 * @return Number of balls, 0 if no valid joystick is selected or the platform has no balls
 */
static int modjoy_balls( INSTANCE * my, intptr_t * params )
{
    return ( libjoy_balls() ) ;
}

/* --------------------------------------------------------------------------- */
/**
 * @brief The direction of a POV hat of the selected joystick.
 * @param hat Number of the hat, from 0
 * @return JOY_HAT_CENTERED, or a combination of JOY_HAT_UP, JOY_HAT_RIGHT, JOY_HAT_DOWN and JOY_HAT_LEFT (JOY_HAT_RIGHTUP and so on); 0 if no valid joystick is selected
 */
static int modjoy_get_hat( INSTANCE * my, intptr_t * params )
{
    return ( libjoy_get_hat( params[0] ) ) ;
}

/* --------------------------------------------------------------------------- */
/**
 * @brief Reads the motion of a trackball of the selected joystick.
 * @param ball Number of the ball, from 0
 * @param dx Variable that receives the horizontal motion
 * @param dy Variable that receives the vertical motion
 * @return 0 on success, -1 on failure, if no valid joystick is selected or the platform has no balls
 */
static int modjoy_get_ball( INSTANCE * my, intptr_t * params )
{
    return ( libjoy_get_ball( params[0], ( int* )params[1], ( int* )params[2] ) ) ;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Reads the accelerometer of the selected joystick, on platforms that have one.
 * @param x Variable that receives the acceleration on the X axis
 * @param y Variable that receives the acceleration on the Y axis
 * @param z Variable that receives the acceleration on the Z axis
 * @return 0 when read, -1 when there is no accelerometer (always on desktop builds)
 */
static int modjoy_get_accel( INSTANCE * my, intptr_t * params )
{
    return ( libjoy_get_accel( ( int * ) params[0], ( int * ) params[1], ( int * ) params[2] ) );
}

/* --------------------------------------------------------------------------- */
/* --------------------------------------------------------------------------- */
/* --------------------------------------------------------------------------- */

/* --------------------------------------------------------------------------- */
/**
 * @brief The number of buttons of a joystick.
 * @param joy Number of the joystick, from 0
 * @return Number of buttons, 0 if the joystick does not exist
 */
static int modjoy_buttons_specific( INSTANCE * my, intptr_t * params )
{
    return ( libjoy_buttons_specific( params[0] ) ) ;
}

/* --------------------------------------------------------------------------- */
/**
 * @brief The number of axes of a joystick.
 * @param joy Number of the joystick, from 0
 * @return Number of axes, 0 if the joystick does not exist
 */
static int modjoy_axes_specific( INSTANCE * my, intptr_t * params )
{
    return ( libjoy_axes_specific( params[0] ) ) ;
}

/* --------------------------------------------------------------------------- */
/**
 * @brief Whether a button of a joystick is pressed.
 * @param joy Number of the joystick, from 0
 * @param button Number of the button, from 0
 * @return 1 if pressed, 0 if not or if the joystick or button does not exist
 */
static int modjoy_get_button_specific( INSTANCE * my, intptr_t * params )
{
    return ( libjoy_get_button_specific( params[0], params[1] ) );
}

/* --------------------------------------------------------------------------- */
/**
 * @brief The position of an axis of a joystick.
 * @param joy Number of the joystick, from 0
 * @param axis Number of the axis, from 0
 * @return Position, from -32768 to 32767; 0 if the joystick or axis does not exist
 */
static int modjoy_get_position_specific( INSTANCE * my, intptr_t * params )
{
    return ( libjoy_get_position_specific( params[0], params[1] ) );
}

/* --------------------------------------------------------------------------- */
/* Added by Sandman */
/* --------------------------------------------------------------------------- */
/**
 * @brief The number of POV hats of a joystick.
 * @param joy Number of the joystick, from 0
 * @return Number of hats, 0 if the joystick does not exist
 */
static int modjoy_hats_specific( INSTANCE * my, intptr_t * params )
{
    return ( libjoy_hats_specific( params[0] ) ) ;
}

/* --------------------------------------------------------------------------- */
/**
 * @brief The number of trackballs of a joystick.
 * @param joy Number of the joystick, from 0
 * @return Number of balls, 0 if the joystick does not exist or the platform has no balls
 */
static int modjoy_balls_specific( INSTANCE * my, intptr_t * params )
{
    return ( libjoy_balls_specific( params[0] ) ) ;
}

/* --------------------------------------------------------------------------- */
/**
 * @brief The direction of a POV hat of a joystick.
 * @param joy Number of the joystick, from 0
 * @param hat Number of the hat, from 0
 * @return JOY_HAT_CENTERED, or a combination of JOY_HAT_UP, JOY_HAT_RIGHT, JOY_HAT_DOWN and JOY_HAT_LEFT (JOY_HAT_RIGHTUP and so on); 0 if the joystick or hat does not exist
 */
static int modjoy_get_hat_specific( INSTANCE * my, intptr_t * params )
{
    return ( libjoy_get_hat_specific( params[0], params[1] ) );
}

/* --------------------------------------------------------------------------- */
/**
 * @brief Reads the motion of a trackball of a joystick.
 * @param joy Number of the joystick, from 0
 * @param ball Number of the ball, from 0
 * @param dx Variable that receives the horizontal motion
 * @param dy Variable that receives the vertical motion
 * @return 0 on success, -1 on failure, if the joystick or ball does not exist or the platform has no balls
 */
static int modjoy_get_ball_specific( INSTANCE * my, intptr_t * params )
{
    return ( libjoy_get_ball_specific( params[0], params[1], ( int * ) params[2], ( int * ) params[3] ) );
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Reads the accelerometer of a joystick, on platforms that have one.
 * @param joy Number of the joystick, from 0
 * @param x Variable that receives the acceleration on the X axis
 * @param y Variable that receives the acceleration on the Y axis
 * @param z Variable that receives the acceleration on the Z axis
 * @return 0 when read, -1 when there is no accelerometer (always on desktop builds)
 */
static int modjoy_get_accel_specific( INSTANCE * my, intptr_t * params )
{
    return ( libjoy_get_accel_specific( params[0], ( int * ) params[1], ( int * ) params[2], ( int * ) params[3] ) );
}

/* ----------------------------------------------------------------- */
/* exports                                                           */
/* ----------------------------------------------------------------- */

#include "mod_joy_exports.h"

/* ----------------------------------------------------------------- */
