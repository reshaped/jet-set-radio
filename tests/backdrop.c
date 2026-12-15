#include <assert.h>
#include "midpoint.h"
#include "stages/resources.h"
#include "stages/draw.h"

Model *backdrop_model_a, *backdrop_model_b, *backdrop_model_c;
TextureList *backdrop_texture_a, *backdrop_texture_b, *backdrop_texture_c;
int backdrop_speed_a, backdrop_speed_b, backdrop_speed_c;
int stage_backdrop_active, stage_backdrop_mode;
#define LAYERS 3

static int midpoint, yaw, angles[LAYERS], layer;
static Model models[LAYERS];

int port_is_midpoint(void)
{
    return midpoint;
}

void njControl3D(Uint32 flags)
{
}
void njSetConstantAttr(Uint32 mask, Uint32 flags)
{
}
void njUnitTransPortion(NJS_MATRIX *matrix)
{
}

int njSetTexture(TextureList *textures)
{
    return 0;
}

int njPushMatrix(NJS_MATRIX *matrix)
{
    layer = yaw = 0;
    return 1;
}

void njRotateY(NJS_MATRIX *matrix, Angle angle)
{
    yaw += angle;
}

void njCnkSimpleDrawObject(Model *model)
{
    assert(layer < LAYERS && model == &models[layer]);
    angles[layer++] = yaw;
}

int njPopMatrix(Uint32 count)
{
    assert(layer == LAYERS);
    return 1;
}

/* a draw between ticks repeats the angles of the draw before it */
static void check(void (*draw)(void))
{
    midpoint = 0;
    draw();
    assert(angles[0] == -2 && angles[1] == 10 && angles[2] == 0);
    midpoint = 1;
    draw();
    assert(angles[0] == -2 && angles[1] == 10 && angles[2] == 0);
    midpoint = 0;
    draw();
    assert(angles[0] == -4 && angles[1] == 20 && angles[2] == 0);
}

int main(void)
{
    set_stage_backdrop(models, models + 1, models + 2, 0, 0, 0, -2, 10, 0);
    check(draw_centered_backdrop);
    check(draw_stage_backdrop);
    return 0;
}
