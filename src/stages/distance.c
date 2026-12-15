#include "stages/view.h"
#include "stages/draw.h"

float camera_distance_squared(Vec3 *p)
{
    float x = p->x - stage_camera_position.x;
    float y = p->y - stage_camera_position.y;
    float z = p->z - stage_camera_position.z;
    return x * x + y * y + z * z;
}
