#include "stages/light_prop.h"

void draw_light_prop(LightProp *prop)
{
    if (in_range_a(prop->position.x, prop->position.z) &&
        in_view_a(&prop->position)) {
        apply_cell_lighting();
        njControl3D(NJD_CONTROL_3D_SHADOW);
        njSetTexture(prop->textures);
        draw_visible_tree_easy(prop->model, range_a_limit);
    }
}
