#ifndef JGR_CELL_SEARCH_H
#define JGR_CELL_SEARCH_H

#include "stages/maps.h"

/* set found to the index of the first volume in cell->member that holds
 * point. when none does, found ends at cell->member_count */
#define SEARCH_VOLUMES(cell, point, member, found)                             \
    do {                                                                       \
        unsigned offset;                                                       \
        found = 0;                                                             \
        offset = found << 3;                                                   \
        offset += found;                                                       \
        offset <<= 4;                                                          \
        while (found < cell->member##_count) {                                 \
            if (in_volume(point,                                               \
                          (ConvexVolume *)((char *)cell->member + offset)))    \
                break;                                                         \
            ++found;                                                           \
            offset += sizeof(ConvexVolume);                                    \
        }                                                                      \
    } while (0)

#endif
