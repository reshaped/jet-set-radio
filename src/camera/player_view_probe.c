#include "camera/view_commands.h"

void approach_view_point(Vec3 *point, Vec3 *target, float weight)
{
    point->x = point->x + (target->x - point->x) * weight;
    point->y = point->y + (target->y - point->y) * weight;
    point->z = point->z + (target->z - point->z) * weight;
}
