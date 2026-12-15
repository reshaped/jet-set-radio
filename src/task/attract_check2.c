#include "task/attract_readiness.h"

int stage3_area_status(int area)
{
    if (area == ATTRACT_PASSAGE) {
        return AREA_READY;
    }
    return area_texture_status(benten_area_zone(area));
}

int benten_area_zone(int area)
{
    switch (area) {
    case 0:
    case 3:
    case 4:
        return 1;
    case 1:
    case 2:
        return 0;
    default:
        return 0;
    }
}
