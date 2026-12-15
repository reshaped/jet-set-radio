#include "enemy/enemy_tracking.h"
#include "motion/vector.h"

int find_enemy_region(EnemyRegions *map, Vec3 *position)
{
    Vec3 local;
    int count, i;
    EnemyRegion *region;

    if (!map) {
        return -1;
    }
    count = map->count;
    if (count <= 0) {
        return -1;
    }

    region = map->regions;
    if (map->matrix) {
        njCalcPoint(map->matrix, position, &local);
        position = &local;
    }

    for (i = 0; i < count; i++, region++) {
        if (region->minimum.x <= position->x &&
            position->x < region->maximum.x &&
            region->minimum.y <= position->y &&
            position->y < region->maximum.y &&
            region->minimum.z <= position->z &&
            position->z < region->maximum.z) {
            return i;
        }
    }
    return -1;
}
