#include <assert.h>
#include "stages/scaled_bounce.h"

static ScaledBounce prop;
static int depth, pushes, matrices, draws, registrations, commands, visible;
static float origin, translation;
float range_a_limit;
int attract_playback;

int njPushMatrixEx(void)
{
    assert(!depth);
    ++pushes;
    return ++depth;
}

int njPopMatrixEx(void)
{
    assert(depth == 1);
    --depth;
    return 1;
}

void translate(float x, float y, float z)
{
    assert(depth && x == prop.position.x);
    translation = origin + x;
}

void njRotateXYZ(NinjaMatrix *m, Angle x, Angle y, Angle z)
{
    assert(depth && !m && x == prop.rotation.x);
}

void scale_matrix(float x, float y, float z)
{
    assert(depth && x == 2 && y == 1 && z == -1);
}

void njGetMatrix(NinjaMatrix *m)
{
    assert(depth && m == MATRIX_ARG(prop.task.matrix));
    prop.task.matrix[3][0] = translation;
}

void njMultiMatrix(NinjaMatrix *dest, NinjaMatrix *src)
{
    assert(depth && !dest && src == MATRIX_ARG(prop.task.matrix));
    ++matrices;
}

float stage_reference_distance_sq(Vec3 *p)
{
    return 0;
}
int in_range_a(float x, float z)
{
    return 1;
}
int in_view_a(Vec3 *p)
{
    return visible;
}
void apply_cell_lighting(void)
{
}
void njControl3D(Uint32 flags)
{
}
int njSetTexture(TextureList *textures)
{
    return 0;
}
void njCnkEasyDrawObject(Model *model)
{
}

void draw_visible_tree_scaled(Model *model, float limit)
{
    assert(depth && matrices > draws);
    ++draws;
}

void register_body(CollisionBody *body, Hit **hits, int id)
{
    assert(!depth && body == prop.body && hits == &prop.hits);
    *hits = 0;
    ++registrations;
}

Command *create_command(Task *task, CommandCallback draw, CommandInit init,
                        CommandCallback destroy, unsigned size)
{
    assert(!depth && task == &prop.task && (task->flags & TASK_MATRIX));
    ++commands;
    return 0;
}

SoundEffect *play_effect(int type, Task *parent, Vec3 *p, int bank, int sound,
                         int channel)
{
    assert(0);
    return 0;
}
void position_effect(SoundEffect *sound, Vec3 *p)
{
    assert(0);
}
void delete_task(Task *task)
{
    assert(0);
}

static void tick(void)
{
    prop.task.flags &= ~(TASK_NEW | TASK_MATRIX);
    step_scaled_bounce(&prop);
    assert((prop.task.flags & TASK_DEFER_MATRIX) && !depth);
}

int main(void)
{
    Task parent = {.id = TASK_STAGE_EFFECTS};
    TaskPlacement placement = {0};
    CollisionBody body = {0};
    prop.task.parent = &parent;
    prop.task.flags = TASK_NEW;
    prop.placement = &placement;
    prop.body = &body;
    prop.sound_id = -1;
    prop.position.x = 12;
    prop.scale = (Vec3){2, 1, -1};

    /* The spawner and the effects parent have different transforms. */
    origin = 50;
    prepare_scaled_bounce(&prop);
    assert(prop.task.matrix[3][0] == 62 && !(prop.task.flags & TASK_AT_REST));
    origin = 0;
    tick();
    assert(prop.task.matrix[3][0] == 12 && (prop.task.flags & TASK_AT_REST));
    tick();
    assert(pushes == 2 && registrations == 3 && commands == 3);

    draw_scaled_bounce(&prop);
    assert(pushes == 2 && !matrices && !draws);
    visible = 1;
    draw_scaled_bounce(&prop);
    assert(pushes == 3 && matrices == 1 && draws == 1 && !depth);

    /* Only the stationary parent allows reuse. */
    parent.id = TASK_CAMERA;
    origin = 5;
    tick();
    assert(prop.task.matrix[3][0] == 17 && !(prop.task.flags & TASK_AT_REST));
    parent.id = TASK_STAGE_EFFECTS;
    origin = 0;
    tick();
    assert(prop.task.flags & TASK_AT_REST);

    PairHit pair = {.other_speed = 10, .other_direction = {1, 0, 0}};
    Hit hit = {.data = &pair};
    prop.hits = &hit;
    tick();
    assert(prop.state == KNOCK_AIRBORNE && !(prop.task.flags & TASK_AT_REST));
    assert(!prop.hits && registrations == 5);
    tick();
    assert(prop.task.matrix[3][0] == 24 && commands == 7);
    return 0;
}
