/* each range is a circle in the XZ plane. update_stage_view centers it
 * offset units ahead of the camera, along the camera's direction */
#include "stages/view.h"
#include "stages/draw.h"

void set_range_a(float radius, float offset)
{
    range_a_limit = radius * radius;
    range_a_offset = offset;
}

void set_stage_range(float radius, float offset)
{
    stage_distance_limit = radius * radius;
    stage_range_offset = offset;
}

void set_range_c(float radius, float offset)
{
    range_c_limit = radius * radius;
    range_c_offset = offset;
}

int in_range_a(float x, float z)
{
    float dx = range_a_x - x;
    float dz = range_a_z - z;
    return dx * dx + dz * dz < range_a_limit;
}

int stage_in_range(float x, float z)
{
    float dx = stage_range_x - x;
    float dz = stage_range_z - z;
    return dx * dx + dz * dz < stage_distance_limit;
}

int in_range_c(float x, float z)
{
    float dx = range_c_x - x;
    float dz = range_c_z - z;
    return dx * dx + dz * dz < range_c_limit;
}
