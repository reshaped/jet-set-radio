#include "motion/projected.h"

Vec3 motion_offset;

void draw_easy_motion_offset(Model *model, Motion *motion, float frame, float x,
                             float y, float z)
{
    motion_offset.x = x;
    motion_offset.y = y;
    motion_offset.z = z;
    draw_motion(model, motion, frame, MESH_EASY_OFFSET);
}

void draw_motion_offset(Model *model, Motion *motion, float frame, float x,
                        float y, float z)
{
    motion_offset.x = x;
    motion_offset.y = y;
    motion_offset.z = z;
    draw_motion(model, motion, frame, MESH_SIMPLE_OFFSET);
}
