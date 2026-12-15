#include "stages/kogane/track_prop.h"

void draw_stage2_track_prop(TrackProp *prop)
{
    if (in_range_a(prop->position.x, prop->position.z) &&
        in_view_a(&prop->position)) {
        apply_cell_lighting();
        njControl3D(NJD_CONTROL_3D_SHADOW);
        njSetTexture(prop->textures);
        njCnkEasyDrawMotion(prop->model, prop->track, prop->frame);
    }
}
