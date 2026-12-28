// WL_UTILS.H

#ifndef __WL_UTILS_H_
#define __WL_UTILS_H_

#include <stddef.h>
#include "wl_types.h"

#define SafeMalloc(s)    safe_malloc ((s),__FILE__,__LINE__)
#define FRACBITS         16

void     *safe_malloc (size_t size, const char *fname, uint32_t line);

static inline fixed FixedMul (fixed a, fixed b)
{
    return (fixed)(((int64_t)a * b + 0x8000) >> FRACBITS);
}

static inline fixed FixedDiv (fixed a, fixed b)
{
    return (fixed)(((int64_t)a * (1 << FRACBITS)) / b);
}

word     READWORD (byte *ptr);
longword READLONGWORD (byte *ptr);

#endif
