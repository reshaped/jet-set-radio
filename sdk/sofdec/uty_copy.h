#ifndef SOFDEC_UTY_COPY_H
#define SOFDEC_UTY_COPY_H

#include "uty.h"

/* copy the four elements at src to dst[offset] through dst[offset + 3]. all
 * four are loaded into v0 to v3 before any is stored. the caller declares src,
 * dst and v0 to v3, and src moves past the four */
#define COPY_FOUR(offset)                                                      \
    do {                                                                       \
        v0 = *src++;                                                           \
        v1 = *src++;                                                           \
        v2 = *src++;                                                           \
        v3 = *src++;                                                           \
        dst[(offset) + 0] = v0;                                                \
        dst[(offset) + 1] = v1;                                                \
        dst[(offset) + 2] = v2;                                                \
        dst[(offset) + 3] = v3;                                                \
    } while (0)

#endif
