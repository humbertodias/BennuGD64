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

#include "b_crypt.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bgddl.h"
#include "bgd_handles.h"

/* --------------------------------------------------------------------------- */

/**
 * @brief Prepares a key for CRYPT_ENCRYPT and CRYPT_DECRYPT.
 * @param method CRYPT_DES or CRYPT_3DES
 * @param key Address or handle of the key: 8 bytes for CRYPT_DES, 24 for CRYPT_3DES
 * @return Handle of the prepared key (a small number, not a memory address), for CRYPT_DEL to free; 0 if the method is not CRYPT_DES or CRYPT_3DES, the key address is 0 or the key is rejected
 */
static int modcrypt_new( INSTANCE * my, intptr_t * params )
{
    char * key = ( char * ) bgd_ptr( params[1] );
    if ( !key ) return 0;
    return ( bgd_handle_put( crypt_create( params[0], key ) ) );
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Frees a key prepared with CRYPT_NEW.
 * @param handle Key handle; 0 and invalid handles are ignored
 * @return 1
 */
static int modcrypt_del( INSTANCE * my, intptr_t * params )
{
    crypt_destroy( ( crypt_handle * ) bgd_handle_get( params[0] ) );
    bgd_handle_free( params[0] );
    return 1;
}

/* --------------------------------------------------------------------------- */

static int __crypt( crypt_handle * ch, char * in, char * out, int blocks, int enc )
{
    if ( !ch || !in || !out || blocks <= 0 ) return -1;

    while ( blocks-- )
    {
        if ( crypt_data( ch, in, out, 8, enc ) <= 0 ) return -1;
        in += 8;
        out += 8;
    }

    return 0;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Encrypts data in 8-byte blocks (ECB mode) with a key prepared by CRYPT_NEW.
 * @param handle Key handle
 * @param source Address or handle of the data to encrypt
 * @param target Address or handle of the block where the encrypted data is written
 * @param blocks Number of 8-byte blocks
 * @return 0 on success; -1 if the handle is invalid, an address is 0, or blocks is not positive
 */
static int modcrypt_encrypt( INSTANCE * my, intptr_t * params )
{
    return ( __crypt( ( crypt_handle * ) bgd_handle_get( params[0] ), ( char * ) bgd_ptr( params[1] ), ( char * ) bgd_ptr( params[2] ), params[3], 1 ) );
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Decrypts data in 8-byte blocks (ECB mode) with a key prepared by CRYPT_NEW.
 * @param handle Key handle
 * @param source Address or handle of the encrypted data
 * @param target Address or handle of the block where the decrypted data is written
 * @param blocks Number of 8-byte blocks
 * @return 0 on success; -1 if the handle is invalid, an address is 0, or blocks is not positive
 */
static int modcrypt_decrypt( INSTANCE * my, intptr_t * params )
{
    return ( __crypt( ( crypt_handle * ) bgd_handle_get( params[0] ), ( char * ) bgd_ptr( params[1] ), ( char * ) bgd_ptr( params[2] ), params[3], 0 ) );
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Encrypts data in 8-byte blocks (ECB mode) with a key.
 * @param method CRYPT_DES or CRYPT_3DES
 * @param key Address or handle of the key: 8 bytes for CRYPT_DES, 24 for CRYPT_3DES
 * @param source Address or handle of the data to encrypt
 * @param target Address or handle of the block where the encrypted data is written
 * @param blocks Number of 8-byte blocks
 * @return 0 on success; -1 if the method or key is rejected, an address is 0, or blocks is not positive
 */
static int modcrypt_encrypt2( INSTANCE * my, intptr_t * params )
{
    int r;
    char * key = ( char * ) bgd_ptr( params[1] );
    crypt_handle * ch = key ? crypt_create( params[0], key ) : NULL;
    r = __crypt( ch, ( char * ) bgd_ptr( params[2] ), ( char * ) bgd_ptr( params[3] ), params[4], 1 );
    crypt_destroy( ch );
    return r;
}

/* --------------------------------------------------------------------------- */

/**
 * @brief Decrypts data in 8-byte blocks (ECB mode) with a key.
 * @param method CRYPT_DES or CRYPT_3DES
 * @param key Address or handle of the key: 8 bytes for CRYPT_DES, 24 for CRYPT_3DES
 * @param source Address or handle of the encrypted data
 * @param target Address or handle of the block where the decrypted data is written
 * @param blocks Number of 8-byte blocks
 * @return 0 on success; -1 if the method or key is rejected, an address is 0, or blocks is not positive
 */
static int modcrypt_decrypt2( INSTANCE * my, intptr_t * params )
{
    int r;
    char * key = ( char * ) bgd_ptr( params[1] );
    crypt_handle * ch = key ? crypt_create( params[0], key ) : NULL;
    r = __crypt( ch, ( char * ) bgd_ptr( params[2] ), ( char * ) bgd_ptr( params[3] ), params[4], 0 );
    crypt_destroy( ch );
    return r;
}

/* --------------------------------------------------------------------------- */
/* exports                                                                     */
/* --------------------------------------------------------------------------- */

#include "mod_crypt_exports.h"

/* --------------------------------------------------------------------------- */
