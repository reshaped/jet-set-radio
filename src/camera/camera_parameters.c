#include "motion/shadow.h"

Vec3 shadow_projection_scale = {PLAY_SHADOW_XZ, PLAY_SHADOW_Y, PLAY_SHADOW_XZ};

void set_shadow_projection_scale(float x, float y, float z)
{
    shadow_projection_scale.x = x;
    shadow_projection_scale.y = y;
    shadow_projection_scale.z = z;
}
