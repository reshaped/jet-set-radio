#include "draw/ninja_state.h"
#include "stages/resources.h"
#include "draw/matrix.h"
#include "stages/draw.h"
#ifdef NONMATCHING
#include "midpoint.h"
#define BACKDROP_TICK (!port_is_midpoint())
#else
#define BACKDROP_TICK 1
#endif

void set_stage_backdrop(Model *a, Model *b, Model *c, TextureList *ta,
                        TextureList *tb, TextureList *tc, int speed_a,
                        int speed_b, int speed_c)
{
    backdrop_model_a = a;
    backdrop_model_b = b;
    backdrop_model_c = c;
    backdrop_texture_a = ta;
    backdrop_texture_b = tb;
    backdrop_texture_c = tc;
    backdrop_speed_a = speed_a;
    backdrop_speed_b = speed_b;
    backdrop_speed_c = speed_c;
    stage_backdrop_active = a != 0;
}

#define DRAW_LAYER(model, textures)                                            \
    if (model) {                                                               \
        if (textures)                                                          \
            njSetTexture(textures);                                            \
        njCnkSimpleDrawObject(model);                                          \
    }

/* the layers share one matrix, which turns before each layer by its angle
 * less the previous layer's. each layer then draws at its own angle. A and
 * B turn by their speeds once a tick, and C stays at angle 0. each function
 * that expands this keeps its own angles. center clears the translation,
 * which keeps the layers on the camera */
#define DRAW_BACKDROP(center)                                                  \
    static int angle_a, angle_b, angle_c;                                      \
    if (BACKDROP_TICK) {                                                       \
        angle_a += backdrop_speed_a;                                           \
        angle_b += backdrop_speed_b;                                           \
    }                                                                          \
    njControl3D(NJD_CONTROL_3D_CNK_CONSTANT_ATTR);                             \
    njSetConstantAttr(-1, NJD_FST_IL | NJD_FST_IS | NJD_FST_IA);               \
    njPushMatrix(0);                                                           \
    if (center)                                                                \
        njUnitTransPortion(0);                                                 \
    njRotateY(0, angle_a);                                                     \
    DRAW_LAYER(backdrop_model_a, backdrop_texture_a);                          \
    njRotateY(0, angle_b - angle_a);                                           \
    DRAW_LAYER(backdrop_model_b, backdrop_texture_b);                          \
    njRotateY(0, angle_c - angle_b);                                           \
    DRAW_LAYER(backdrop_model_c, backdrop_texture_c);                          \
    njPopMatrix(1)

void draw_centered_backdrop(void)
{
    DRAW_BACKDROP(1);
}

void draw_stage_backdrop(void)
{
    DRAW_BACKDROP(0);
}

#undef DRAW_BACKDROP
#undef DRAW_LAYER

void set_stage_backdrop_mode(int value)
{
    stage_backdrop_mode = value;
}
