#include "task/attract_readiness.h"

int stage2_area_status(int area)
{
    /* the passage has no read list. area 1 has one, but counts as ready
     * unchecked */
    if (area == ATTRACT_PASSAGE || area == 1) {
        return AREA_READY;
    }
    /* Kogane's areas 0, 1 and 3 read the same archive, STAGE2TXP_AREA1.
     * areas 0 and 3 are ready once any of the three is */
    if (area == 0 || area == 3) {
        int status = area_texture_status(0);
        if (status != AREA_READY) {
            status = area_texture_status(3);
            if (status != AREA_READY) {
                status = area_texture_status(1);
            }
        }
        return status;
    }
    return area_texture_status(area);
}
