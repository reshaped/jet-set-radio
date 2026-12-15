#include "draw/ninja_state.h"
#include "enemy/helicopter/helicopter.h"
#include "draw/material.h"
#include "stages/draw.h"
#include "motion/mesh.h"

int helicopter_fade(BoundingSphere *bounds, float start, float end)
{
    float depth;

    if (!sphere_depth_visible(&bounds->center, bounds->radius, end, &depth)) {
        return HELICOPTER_UNSEEN;
    }
    if (depth < start) {
        njControl3D(NJD_CONTROL_3D_NO_CLIP_CHECK |
                    NJD_CONTROL_3D_CNK_CONSTANT_ATTR);
        return HELICOPTER_NEAR;
    }
    njControl3D(NJD_CONTROL_3D_NO_CLIP_CHECK | NJD_CONTROL_3D_OFFSET_MATERIAL |
                NJD_CONTROL_3D_CNK_CONSTANT_ATTR);
    helicopter_material.alpha = (start - depth) / (end - start);
    set_constant_material(&helicopter_material);
    njSetConstantAttr(-1, NJD_FST_UA);
    return HELICOPTER_FADING;
}
