/* A hidden pulsing spawn must release its shared model's scale flags. */
#include <assert.h>
#include "stages/spawn_task.h"
#include "draw/ninja_state.h"

NinjaMaterial stage_spawn_material;
static Model near, far, left, right;
static float distance;
static int draws, textures;

int stage_in_range(float x, float z)
{
    return 1;
}
int in_view_b(Vec3 *p)
{
    return 1;
}
float camera_distance_squared(Vec3 *p)
{
    return distance;
}
void apply_cell_lighting(void)
{
}
int njSetTexture(TextureList *list)
{
    ++textures;
    return 0;
}
void njControl3D(Uint32 flags)
{
}
void njSetConstantAttr(Uint32 a, Uint32 b)
{
}
void njSetConstantMaterial(NJS_ARGB *color)
{
}

void draw_key_motion(Model *model, KeyMotion *motion, float frame)
{
    assert(left.flags == MODEL_UNIT_ROTATION);
    assert(right.flags == MODEL_UNIT_POSITION);
    ++draws;
}

int main(void)
{
    SpawnTask spawn = {.pulse = PULSE_EXPAND,
                       .left = &left,
                       .right = &right,
                       .model = &near,
                       .near_model = &near,
                       .far_model = &far};
    left.flags = MODEL_UNIT_ROTATION | MODEL_UNIT_SCALE;
    right.flags = MODEL_UNIT_POSITION | MODEL_UNIT_SCALE;
    distance = 624;
    draw_stage_spawn(&spawn);
    assert(!draws && textures == 1);
    assert(left.flags == (MODEL_UNIT_ROTATION | MODEL_UNIT_SCALE));
    assert(right.flags == (MODEL_UNIT_POSITION | MODEL_UNIT_SCALE));
    distance = 625;
    draw_stage_spawn(&spawn);
    assert(draws == 1 && textures == 2);
    spawn.model = &far;
    draw_stage_spawn(&spawn);
    assert(draws == 2 && textures == 3);
    assert((left.flags & right.flags) & MODEL_UNIT_SCALE);
    return 0;
}
