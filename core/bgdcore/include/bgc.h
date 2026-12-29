/*
 * bgdcore: the engine as plain C functions (bgc_*), without INSTANCE, params[]
 * or a DCB (doc/native.md, "Engine library").
 *
 * A module's system functions are glue over these: they unpack params[],
 * call bgc_* and pack the result. A native build calls them directly where
 * bgdc knows how (bgdcore_native.h). Both run the same code, so a native game
 * gets the same results as bgdi.
 */

#ifndef __BGC_H
#define __BGC_H

#include "bgc_math.h"
#include "bgc_mathi.h"
#include "bgc_mem.h"
#include "bgc_rand.h"
#include "bgc_regex.h"
#include "bgc_sort.h"
#include "bgc_string.h"
#include "bgc_time.h"

#endif
