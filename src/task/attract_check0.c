#include "task/attract_readiness.h"

int stage1_area_status(int area)
{
    /* Shibuya's area 0 has an empty read list. its passage has no read list
     * at all */
    if (area == ATTRACT_PASSAGE || area == 0) {
        return AREA_READY;
    }
    return area_texture_status(area);
}
