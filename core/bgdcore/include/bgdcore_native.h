/*
 * The system functions that a native build calls in bgdcore directly, instead
 * of through the interpreter's calling convention (doc/native.md).
 *
 *   X( name, parameter types, result, C function )
 *
 * name and parameter types are those the module exports (mod_*_exports.h):
 * I (int) and F (float) arguments, and S (string), which the C function gets
 * as a const char * and which is discarded after the call, as the glue does.
 * The result is F (float), I (int) or B (byte). bgdc --native
 * (core/bgdc/src/native_c.c) turns a SYSCALL of a function listed here into
 * VMN_BGC_F or VMN_BGC_I (core/bgdrtm/src/vm_native.h), which pass the
 * arguments as the module's glue does. Only functions without effects on the
 * instance or the VM: the glue and the direct call must give the same result.
 * State of their own, such as rand()'s, is fine: both go through the same C.
 *
 * A function is matched by name and signature. mod_mathi exports some with
 * the same name and signature as mod_math (ABS "F", FGET_ANGLE "IIII"...):
 * their code is the same, so bgc_math_* stands for both. Before adding a
 * function, check that no other module exports it with another meaning.
 */

#ifndef __BGDCORE_NATIVE_H
#define __BGDCORE_NATIVE_H

#define BGDCORE_NATIVE_TABLE( X ) \
    X( "ABS",        "F",    F, bgc_math_abs        ) \
    X( "POW",        "FF",   F, bgc_math_pow        ) \
    X( "SQRT",       "F",    F, bgc_math_sqrt       ) \
    X( "COS",        "F",    F, bgc_math_cos        ) \
    X( "SIN",        "F",    F, bgc_math_sin        ) \
    X( "TAN",        "F",    F, bgc_math_tan        ) \
    X( "ACOS",       "F",    F, bgc_math_acos       ) \
    X( "ASIN",       "F",    F, bgc_math_asin       ) \
    X( "ATAN",       "F",    F, bgc_math_atan       ) \
    X( "ATAN2",      "FF",   F, bgc_math_atan2      ) \
    X( "ISINF",      "F",    I, bgc_math_isinf      ) \
    X( "ISNAN",      "F",    I, bgc_math_isnan      ) \
    X( "FINITE",     "F",    I, bgc_math_finite     ) \
    X( "FGET_ANGLE", "IIII", I, bgc_math_fget_angle ) \
    X( "FGET_DIST",  "IIII", I, bgc_math_fget_dist  ) \
    X( "NEAR_ANGLE", "III",  I, bgc_math_near_angle ) \
    X( "GET_DISTX",  "II",   I, bgc_math_get_distx  ) \
    X( "GET_DISTY",  "II",   I, bgc_math_get_disty  ) \
    X( "RAND_SEED",  "I",    I, bgc_rand_seed       ) \
    X( "RAND",       "II",   I, bgc_rand            ) \
    X( "STRLEN",     "S",    I, bgc_str_len         ) \
    X( "LEN",        "S",    I, bgc_str_len         ) \
    X( "ATOI",       "S",    I, bgc_str_atoi        ) \
    X( "ATOF",       "S",    F, bgc_str_atof        ) \
    X( "ASC",        "S",    B, bgc_str_asc         ) \
    X( "FIND",       "SS",   I, bgc_str_find0       ) \
    X( "FIND",       "SSI",  I, bgc_str_find        )

#endif
