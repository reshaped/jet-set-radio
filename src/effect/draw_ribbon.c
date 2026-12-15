#include "draw/rectangle.h"
#include "effect/ribbon.h"
#include "draw/sprites.h"
#include "motion/mesh.h"

void draw_ribbon(Task *task)
{
    TrackPolygon polygon;
    unsigned i;
    if (sphere_visible(&RIBBON(task)->history[0][0][0], EFFECT_CULL_RADIUS,
                       EFFECT_DRAW_DISTANCE) &&
        RIBBON(task)->visible) {
        njSetTexture(RIBBON(task)->textures);
        njSetTextureNum(0);
        for (i = 0; i < 2; i++) {
            polygon.colors = RIBBON(task)->colors[i];
            polygon.uv = RIBBON(task)->uv[i];
            polygon.count = RIBBON(task)->count * 2;
            polygon.positions = RIBBON(task)->points[i];
            njDrawPolygon3D(&polygon, RIBBON(task)->count * 2,
                            NJD_USE_TEXTURE | NJD_TRANSPARENT | NJD_FILL);
        }
    }
}
