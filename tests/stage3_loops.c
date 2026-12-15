#include <assert.h>
#include "stages/benten/loop.h"

static Stage3LoopProp *owner;
static float distance_sq;
static int step, draws, groups, bodies, removed;
static int body_only;

void delete_task(Task *task)
{
    assert(task == &owner->task && step == 0);
    ++removed;
}

int njPushMatrixEx(void)
{
    assert(!step);
    step = 1;
    return 1;
}

void njTranslateEx(Vec3 *position)
{
    assert(position == &owner->position && step == 1);
    step = 2;
}

void njRotateEx(Angles *rotation, int order)
{
    assert(rotation == &owner->rotation && !order && step == 2);
    step = 3;
}

void njScaleEx(Vec3 *scale)
{
    assert(scale == &owner->scale && step == 3);
    step = 4;
}

void njGetMatrix(float matrix[4][4])
{
    assert(matrix == owner->task.matrix && step == 4);
    assert(owner->task.flags & TASK_MATRIX);
    step = 5;
}

float stage_reference_distance_sq(Vec3 *position)
{
    assert(position == &owner->position && step == 5);
    step = 6;
    return distance_sq;
}

void queue_prop_draw(Task *task, TextureList *textures, Model *model,
                     Motion *motion, float frame)
{
    assert(step == 6 && task == &owner->task);
    assert(textures == owner->textures && model == owner->model);
    assert(motion == owner->motion && frame == owner->frame);
    ++draws;
    step = 7;
}

void register_collision_motion(CollisionGroup *group, Motion *motion,
                               float frame, Hit **hits, int id, Vec3 *points)
{
    assert(step == 7 && !body_only && group == owner->collision);
    assert(motion == owner->motion && frame == owner->frame);
    assert(hits == &owner->collision_hits && id == owner->task.id && !points);
    ++groups;
    step = 8;
}

void register_body_motion(CollisionBody *body, Motion *motion, float frame,
                          Hit **hits, int id, Vec3 *points)
{
    assert(step == (body_only ? 7 : 8) && body == owner->body);
    assert(motion == owner->motion && frame == owner->frame);
    assert(hits == &owner->body_hits && id == owner->task.id && !points);
    ++bodies;
    step = 9;
}

int njPopMatrixEx(void)
{
    assert(step == 6 || step == 9);
    step = 0;
    return 1;
}

static void test_loop(TaskCallback update, int skip_group, float range_sq)
{
    Stage3LoopProp prop = {0};
    Motion motion = {0};
    CollisionBody body = {0};
    CollisionGroup group = {0};
    owner = &prop;
    body_only = skip_group;
    draws = groups = bodies = removed = 0;
    prop.task.flags = 0x100;
    prop.task.id = 1721;
    prop.motion = &motion;
    prop.body = &body;
    prop.collision = &group;
    motion.frames = 4;
    distance_sq = range_sq;
    update(&prop.task);
    assert(prop.state == 1 && !draws && !bodies && !groups);
    assert(prop.task.flags == (0x100 | TASK_MATRIX));
    distance_sq = range_sq - 1;
    update(&prop.task);
    assert(prop.state == 2 && prop.frame == 0 && draws == 1);
    assert(groups == !skip_group && bodies == 1);
    update(&prop.task);
    update(&prop.task);
    assert(prop.state == 2 && prop.frame == 2);
    update(&prop.task);
    assert(prop.state == 2 && !prop.frame && draws == 4);
    /* a clip longer than 0x7fff frames plays on instead of wrapping at once */
    motion.frames = 0x8003;
    prop.frame = 32768;
    update(&prop.task);
    assert(prop.frame == 32769);
    update(&prop.task);
    assert(!prop.frame);
    prop.state = 3;
    update(&prop.task);
    assert(removed == 1 && draws == 7 && bodies == 7);
    assert(groups == (skip_group ? 0 : 7) && !step);
}

int main(void)
{
    test_loop(update_stage3_loop_prop, 0, 62500.0F);
    test_loop(update_stage3_body_loop, 1, 40000.0F);
    return 0;
}
