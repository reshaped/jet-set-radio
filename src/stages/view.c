#include "stages/view.h"
#include "stages/draw.h"
#include "stages/resources.h"

void set_view_a(int angle, float offset)
{
    view_a_angle = angle;
    view_a_offset = offset;
}

void set_view_b(int angle, float offset)
{
    view_b_angle = angle;
    view_b_offset = offset;
}

void set_stage_view(int angle, float offset)
{
    view_angle = angle;
    view_offset = offset;
}

int in_view_a(Vec3 *position)
{
    float dx, dz, side_a, side_b;
    if (stage_camera_direction.y < -STEEP_DOWN) {
        return 1;
    }
    if (stage_camera_direction.y > STEEP_UP) {
        return 1;
    }
    dx = position->x - view_a_origin.x;
    dz = position->z - view_a_origin.z;
    side_a = view_a_edge_a.z * dx - view_a_edge_a.x * dz;
    side_b = dz * view_a_edge_b.x - dx * view_a_edge_b.z;
    if (side_a < 0.0F && side_b < 0.0F) {
        return 1;
    }
    return 0;
}

int in_view_b(Vec3 *position)
{
    float dx, dz, side_a, side_b;
    if (stage_camera_direction.y < -STEEP_DOWN) {
        return 1;
    }
    if (stage_camera_direction.y > STEEP_UP) {
        return 1;
    }
    dx = position->x - view_b_origin.x;
    dz = position->z - view_b_origin.z;
    side_a = view_b_edge_a.z * dx - view_b_edge_a.x * dz;
    side_b = dz * view_b_edge_b.x - dx * view_b_edge_b.z;
    if (side_a < 0.0F && side_b < 0.0F) {
        return 1;
    }
    return 0;
}

int stage_in_view(Vec3 *position)
{
    float dx, dz, side_a, side_b;
    if (stage_camera_direction.y < -STEEP_DOWN) {
        return 1;
    }
    if (stage_camera_direction.y > STEEP_UP) {
        return 1;
    }
    dx = position->x - view_origin.x;
    dz = position->z - view_origin.z;
    side_a = view_edge_a.z * dx - view_edge_a.x * dz;
    side_b = dz * view_edge_b.x - dx * view_edge_b.z;
    if (side_a < 0.0F && side_b < 0.0F) {
        return 1;
    }
    return 0;
}
