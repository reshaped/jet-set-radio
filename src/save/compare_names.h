#ifndef JGR_COMPARE_NAMES_H
#define JGR_COMPARE_NAMES_H

#include "system/byte.h"

static inline int compare_names(const char *a, const char *b)
{
    unsigned char x, y;
    while ((x = load_u8(a++)) == (y = load_u8(b++))) {
        if (!x) {
            return 0;
        }
    }
    return x - y;
}

#endif
