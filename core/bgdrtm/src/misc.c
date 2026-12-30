/*
 *  Copyright © 2006-2013 SplinterGU (Fenix/Bennugd)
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
/*
 * INCLUDES
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

#include "bgdrtm.h"
#include "offsets.h"
#include "dcb.h"
#include "sysprocs_p.h"
#include "xstrings.h"
#include "interpreter_p.h"

#include "fmath.h"

#ifdef TARGET_EMSCRIPTEN
#include "misc_emscripten.h"
#endif
#ifdef TARGET_PSP
#include "misc_psp.h"
#endif
#ifdef TARGET_VITA
#include "misc_vita.h"
#endif
#ifdef TARGET_TVOS
#include "misc_tvos.h"
#endif
#ifdef TARGET_IOS
#include "misc_ios.h"
#endif
#ifdef TARGET_PS2
#include "misc_ps2.h"
#endif
#ifdef TARGET_PS3
#include "misc_ps3.h"
#endif
#ifdef TARGET_PS4
#include "misc_ps4.h"
#endif
#ifdef TARGET_PS5
#include "misc_ps5.h"
#endif

#if defined(TARGET_GP2X_WIZ) || defined(TARGET_CAANOO)
    #include <sys/types.h>
    #include <sys/stat.h>
    #include <fcntl.h>

    #include <sys/mman.h>
#endif

/* --------------------------------------------------------------------------- */

char * appname          = NULL;
char * appexename       = NULL;
char * appexepath       = NULL;
char * appexefullpath   = NULL;

/* --------------------------------------------------------------------------- */

int debug = 0;  /* 1 if running in debug mode      */

/* --------------------------------------------------------------------------- */

/* os versions */
#ifdef _WIN32
#define _OS_ID          OS_WIN32
#endif

#ifdef TARGET_LINUX
#define _OS_ID          OS_LINUX
#endif

#ifdef TARGET_EMSCRIPTEN
/* Fallback only; bgdrtm_entry overwrites this from NUMBER_JOY()
 * (Windows = keyboard, Linux = joystick). */
#define _OS_ID          OS_WIN32
#endif

#ifdef TARGET_BEOS
#define _OS_ID          OS_BEOS
#endif

#ifdef TARGET_MAC
#define _OS_ID          OS_MACOS
#endif

#ifdef TARGET_GP32
#define _OS_ID          OS_GP32
#endif

#ifdef TARGET_DC
#define _OS_ID          OS_DC
#endif

#ifdef TARGET_BSD
#define _OS_ID          OS_BSD
#endif

#ifdef TARGET_GP2X
#ifdef _OS_ID
#undef _OS_ID
#endif
#define _OS_ID          OS_GP2X
#endif

#ifdef TARGET_GP2X_WIZ
#ifdef _OS_ID
#undef _OS_ID
#endif
#define _OS_ID          OS_GP2X_WIZ
#endif

#ifdef TARGET_CAANOO
#ifdef _OS_ID
#undef _OS_ID
#endif
#define _OS_ID          OS_CAANOO
#endif

#ifdef TARGET_DINGUX_A320
#ifdef _OS_ID
#undef _OS_ID
#endif
#define _OS_ID          OS_DINGUX_A320
#endif

#ifdef TARGET_WII
#ifdef _OS_ID
#undef _OS_ID
#endif
#define _OS_ID          OS_WII
#endif

#ifdef TARGET_ANDROID
#ifdef _OS_ID
#undef _OS_ID
#endif
#define _OS_ID          OS_ANDROID
#endif

#ifdef TARGET_SWITCH
#ifdef _OS_ID
#undef _OS_ID
#endif
#define _OS_ID          OS_SWITCH
#endif

#ifdef TARGET_PSP
#ifdef _OS_ID
#undef _OS_ID
#endif
#define _OS_ID          OS_PSP
#endif

#ifdef TARGET_VITA
#ifdef _OS_ID
#undef _OS_ID
#endif
#define _OS_ID          OS_VITA
#endif

#ifdef TARGET_PANDORA
#ifdef _OS_ID
#undef _OS_ID
#endif
#define _OS_ID          OS_PANDORA
#endif

#ifdef TARGET_PS2
#ifdef _OS_ID
#undef _OS_ID
#endif
#define _OS_ID          OS_PS2
#endif

#ifdef TARGET_PS3
#ifdef _OS_ID
#undef _OS_ID
#endif
#define _OS_ID          OS_PS3
#endif

#ifdef TARGET_PS4
#ifdef _OS_ID
#undef _OS_ID
#endif
#define _OS_ID          OS_PS4
#endif

#ifdef TARGET_PS5
#ifdef _OS_ID
#undef _OS_ID
#endif
#define _OS_ID          OS_PS5
#endif

#ifdef TARGET_XBOX360
#ifdef _OS_ID
#undef _OS_ID
#endif
#define _OS_ID          OS_XBOX360
#endif

#ifdef TARGET_XBOX
#ifdef _OS_ID
#undef _OS_ID
#endif
#define _OS_ID          OS_XBOX
#endif

#ifdef TARGET_ZEEBO
#ifdef _OS_ID
#undef _OS_ID
#endif
#define _OS_ID          OS_ZEEBO
#endif

#ifdef TARGET_IOS
#ifdef _OS_ID
#undef _OS_ID
#endif
#define _OS_ID          OS_IOS
#endif

#ifdef TARGET_TVOS
#ifdef _OS_ID
#undef _OS_ID
#endif
#define _OS_ID          OS_LINUX
#endif

/* --------------------------------------------------------------------------- */

#if defined(TARGET_GP2X_WIZ) || defined(TARGET_CAANOO)

#define TIMER_BASE3 0x1980
#define TIMER_REG(x) __bgdrtm_memregl[(TIMER_BASE3 + x) >> 2]

volatile unsigned long *__bgdrtm_memregl = NULL;
int __bgdrtm_memdev = -1;

#ifdef TARGET_CAANOO
static unsigned long caanoo_firmware_version = 0;
#endif

void bgdrtm_ptimer_init(void)
{
#if defined(TARGET_GP2X_WIZ)
    TIMER_REG(0x44) = 0x922;
#else
    if ( caanoo_firmware_version < 1000006 ) /* firmware version < 1.0.6 */
    {
        TIMER_REG(0x44) = 0x922;
    }
    else
    {
        TIMER_REG(0x44) = 0x0FF2;
    }
#endif
    TIMER_REG(0x40) = 0x0c;
    TIMER_REG(0x08) = 0x6b;
}

unsigned long bgdrtm_ptimer_get_ticks_us(void)
{
    TIMER_REG(0x08) = 0x4b;  /* run timer, latch value */
    return TIMER_REG(0);
}

void bgdrtm_ptimer_cleanup(void)
{
    TIMER_REG(0x40) = 0x0c;
    TIMER_REG(0x08) = 0x23;
    TIMER_REG(0x00) = 0;
    TIMER_REG(0x40) = 0;
    TIMER_REG(0x44) = 0;
}

#endif

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : strncmpi
 *
 *  Compare two strings (case-insensitive version)
 *
 *  PARAMS:
 *      str1    first string
 *      str2    second string
 *
 *  RETURN VALUE:
 *      Result of the comparison
 */

#ifndef strncmpi
int strncmpi( char * str1, char * str2, int sz )
{
    while (( *str1 || *str2 ) && sz )
    {
#ifdef _WIN32
        if ( toupper( *str1 ) != toupper( *str2 ) ) return toupper( *str1 ) - toupper( *str2 );
#else
        if ( *str1 != *str2 ) return *str1 - *str2;
#endif
        str1++; str2++; sz--;
    }

    return 0 ;
}
#endif

/* --------------------------------------------------------------------------- */

void bgdrtm_entry( int argc, char * argv[] )
{
    int i;
    int * args = (int *)&GLODWORD( ARGV_TABLE );
#ifndef TARGET_PS2
    char * os_id;
#endif

    /* The scheduler (bgdcore) runs the processes through the interpreter,
     * and ends each frame with the IDE traces. */
    instance_executor = instance_go ;
    scheduler_frame_end = interpreter_frame_end ;
#ifdef TARGET_PS2
    scheduler_hooks_ready = bgdrtm_ps2_video_ready ;
#endif

    GLODWORD( ARGC ) = argc ;

    for ( i = 0 ; i < argc && i < 32; i++ )
    {
        args[i] = string_new( argv[i] ) ;
        string_use( args[i] ) ;
    }

#ifdef TARGET_PS2
    /* getenv() after IOP reset hangs (no ENV on usbhdfsd). */
    GLODWORD( OS_ID ) = _OS_ID ;
    bgdrtm_ps2_entry();
#else
    if ( ( os_id = getenv( "OS_ID" ) ) )
        GLODWORD( OS_ID ) = atol( os_id ) ;
    else
        GLODWORD( OS_ID ) = _OS_ID ;

#ifdef TARGET_EMSCRIPTEN
    bgdrtm_emscripten_entry();
#endif

#ifdef TARGET_PSP
    bgdrtm_psp_entry();
#endif
#ifdef TARGET_VITA
    bgdrtm_vita_entry();
#endif
#ifdef TARGET_TVOS
    bgdrtm_tvos_entry();
#endif
#ifdef TARGET_IOS
    bgdrtm_ios_entry();
#endif
#ifdef TARGET_PS3
    bgdrtm_ps3_entry();
#endif
#ifdef TARGET_PS4
    bgdrtm_ps4_entry();
#endif
#ifdef TARGET_PS5
    bgdrtm_ps5_entry();
#endif
#endif

#if defined(TARGET_GP2X_WIZ) || defined(TARGET_CAANOO)

#ifdef TARGET_CAANOO
    {
        FILE * fp = fopen( "/usr/gp2x/version", "r" );
        if ( fp )
        {
            char *p1, *p2;
            char b[32] = "";

            fgets( b, sizeof(b), fp );
            fclose( fp );

            if ( ( p2 = strchr( b, '.' ) ) )
            {
                *p2++ = '\0';
                caanoo_firmware_version = atol( b ) * 1000000L;
                if ( ( p1 = strchr( p2, '.' ) ) )
                {
                    *p1++ = '\0';
                    caanoo_firmware_version += atol( p2 ) * 1000L;
                    caanoo_firmware_version += atol( p1 );
                }
                else
                {
                    caanoo_firmware_version += atol( p2 ) * 1000L;
                }
            }
        }
    }
#endif

    __bgdrtm_memdev = open( "/dev/mem", O_RDWR );
    __bgdrtm_memregl = mmap( 0, 0x20000, PROT_READ|PROT_WRITE, MAP_SHARED, __bgdrtm_memdev, 0xc0000000 );

    bgdrtm_ptimer_init();
#endif

    init_cos_tables();
}

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : bgdrtm_exit
 *
 *  Exits from the program cleanly ending operations
 *
 *  PARAMS:
 *      INT n: ERROR LEVEL to return to OS
 *
 *  RETURN VALUE:
 *      No value
 *
 */

void bgdrtm_exit( int exit_value )
{
#ifdef TARGET_LIBRETRO
    extern void request_exit_bgd( void );
    request_exit_bgd();
#endif
    int n;
    /* Finalize all modules */
    if ( module_finalize_count )
        for ( n = 0; n < module_finalize_count; n++ )
            module_finalize_list[n]();

#if defined(TARGET_GP2X_WIZ) || defined(TARGET_CAANOO)
    bgdrtm_ptimer_cleanup();

    __bgdrtm_memregl = munmap( 0, 0x20000 ); __bgdrtm_memregl = NULL;
    close( __bgdrtm_memdev ); __bgdrtm_memdev = -1;
#endif

#ifndef TARGET_LIBRETRO
    exit( exit_value ) ;
#else
    ( void ) exit_value;
#endif
}

/* --------------------------------------------------------------------------- */
