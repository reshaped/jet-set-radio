#include "stages/view.h"
#include "stages/group.h"

void set_stage_reference(Vec3 *position)
{
    stage_reference_point.x = position->x;
    stage_reference_point.y = position->y;
    stage_reference_point.z = position->z;
}

void set_stage_velocity(Vec3 *velocity, float speed)
{
    stage_reference_velocity.x = velocity->x;
    stage_reference_velocity.y = velocity->y;
    stage_reference_velocity.z = velocity->z;
    stage_reference_speed = speed;
}

Vec3 *get_stage_reference(void)
{
    return &stage_reference_point;
}

Vec3 *get_stage_velocity(void)
{
    return &stage_reference_velocity;
}

float get_stage_speed(void)
{
    return stage_reference_speed;
}

float stage_reference_distance_sq(Vec3 *p)
{
    float x = p->x - stage_reference_point.x;
    float y = p->y - stage_reference_point.y;
    float z = p->z - stage_reference_point.z;
    return x * x + y * y + z * z;
}
