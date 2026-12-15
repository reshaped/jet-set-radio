#include "object/route_guide.h"

void report_enemy_distance(unsigned type, int count, float distance)
{
    if (route_guide && !(route_guide->flags & ROUTE_REACHED) &&
        route_guide->enemy_distance > distance) {
        route_guide->enemy_distance = distance;
        route_guide->enemy_type = type;
        route_guide->enemy_count = count;
        route_guide->requested = 1;
    }
}
