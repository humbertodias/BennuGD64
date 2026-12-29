/* mod_rand's functions, moved here unchanged except for their arguments
   (modules/mod_rand/mod_rand.c is the glue). */

#include <stdlib.h>

#include "bgc_rand.h"

int32_t bgc_rand_seed( int32_t seed )
{
    srand( seed ) ;
    return 1 ;
}

int32_t bgc_rand( int32_t min, int32_t max )
{
    int num1 = min < max ? min : max ;
    int num2 = min < max ? max : min ;

    /* 64 bits: the range of two ints can exceed INT_MAX */
    int64_t var = ( int64_t ) num2 - num1 + 1;

    /* rand() / ( RAND_MAX + 1.0 ) is below 1, so the offset stays below var */
    if ( var > RAND_MAX )
        return ( int )( num1 + ( int64_t )( rand() * ((( double ) var ) / (( double ) RAND_MAX + 1.0 ) ) ) );
    else
        return num1 + rand() % ( int )var;
}
