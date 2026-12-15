#include "stages/flying_prop.h"

void draw_flying_prop(FlyingProp *prop)
{
    if (in_range_a(prop->position.x, prop->position.z)) {
        njControl3D(NJD_CONTROL_3D_SHADOW);
        njSetTexture(prop->textures);
        draw_motion(prop->model, prop->motion, prop->frame, MESH_EASY);
    }
}
