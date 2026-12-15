#include "stages/view.h"
#include "collision/geometry.h"
#include "collision/volume.h"

float stage_reference_side(Plane *plane)
{
    Vec3 delta, normal;
    Vec3 *position = get_stage_reference();
    delta.x = position->x - plane->point.x;
    delta.y = position->y - plane->point.y;
    delta.z = position->z - plane->point.z;
    normal.x = plane->normal.x;
    normal.y = plane->normal.y;
    normal.z = plane->normal.z;
    return vector_dot(&delta, &normal);
}
