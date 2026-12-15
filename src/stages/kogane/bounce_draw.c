#include "stages/kogane/bounce.h"

void draw_stage2_bounce(Stage2Bounce *prop)
{
    if (in_range_a(prop->position.x, prop->position.z) &&
        in_view_a(&prop->position)) {
        apply_cell_lighting();
        njControl3D(NJD_CONTROL_3D_SHADOW);
        njSetTexture(prop->textures);
        draw_visible_tree_scaled(prop->model, range_a_limit);
    }
}
