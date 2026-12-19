#include <assert.h>
#include "timing.h"
#include "effect/player_effect_assets.h"
#include "stages/benten/district.h"
#include "stages/prop_callbacks.h"
#include "stages/shibuya/motion_prop.h"
#include "stages/stage_targets.h"

static int depth, placements, registrations, commands, queries;
static float origin, x, distance_sq;
static Motion motion = {.frames = 3};
static Task effects = {.id = TASK_STAGE_EFFECTS};
int queue_busy;
Model *player_effect_models[PLAYER_EFFECT_COUNT];
Motion *player_effect_motions[PLAYER_EFFECT_COUNT] = {[2] = &motion};

int njPushMatrixEx(void)
{
    assert(!depth);
    return ++depth;
}

int njPopMatrixEx(void)
{
    assert(depth == 1);
    --depth;
    return 1;
}

void translate(float dx, float dy, float dz)
{
    assert(depth);
    x = dx;
}

void njRotateXYZ(NinjaMatrix *m, Angle a, Angle b, Angle c)
{
    assert(depth && !m && b == 10);
}

void njTranslateEx(Vec3 *p)
{
    translate(p->x, p->y, p->z);
}

void njScaleEx(Vec3 *scale)
{
    assert(depth && scale->y == 2);
}

void njGetMatrix(NinjaMatrix *m)
{
    (*(float (*)[4][4])m)[3][0] = origin + (depth ? x : 0);
    ++placements;
}

float stage_reference_distance_sq(Vec3 *p)
{
    return distance_sq;
}

void register_body(CollisionBody *body, Hit **hits, int id)
{
    assert(!depth && body);
    ++registrations;
    *hits = 0;
}

Command *create_command(Task *task, CommandCallback draw, CommandInit init,
                        CommandCallback destroy, unsigned size)
{
    assert(!depth && (task->flags & TASK_MATRIX));
    ++commands;
    return 0;
}

void queue_prop_draw(Task *task, TextureList *textures, Model *model, Motion *m,
                     float frame)
{
    assert(!depth && (task->flags & TASK_MATRIX));
    ++commands;
}

void update_target_area(Task *task)
{
}

void update_target_instance(TargetState *state, int *hit)
{
    ++queries;
    *hit = 0;
}

void mark_target_complete(int group)
{
    assert(0);
}

int stage_in_range(float x, float z)
{
    return 0;
}
int in_view_a(Vec3 *p)
{
    return 0;
}
void njControl3D(Uint32 flags)
{
}
void njSetConstantAttr(Uint32 mask, Uint32 value)
{
}
void njSetConstantMaterial(NJS_ARGB *material)
{
}
int njSetTexture(TextureList *textures)
{
    return 0;
}
void njCnkSimpleDrawObject(Model *model)
{
}
int draw_motion(Model *model, Motion *m, float frame, int mode)
{
    return 0;
}

static void tick(Task *task, TaskCallback update)
{
    task->flags &= ~(TASK_NEW | TASK_MATRIX);
    update(task);
    assert(!depth && (task->flags & TASK_MATRIX));
}

static void prepare_motion(Task *task)
{
    prepare_stage1_motion_prop((Stage1MotionProp *)task);
}

static void motion_prop(void)
{
    CollisionBody body = {0};
    Stage1MotionProp prop = {.task = {.parent = &effects, .flags = TASK_NEW},
                             .position.x = 5,
                             .rotation.y = 10,
                             .body = &body};
    Task *task = &prop.task;
    origin = 20;
    prepare_stage1_motion_prop(&prop);
    assert(!(task->flags & TASK_AT_REST) && task->matrix[3][0] == 25);
    origin = 0;
    tick(task, prepare_motion);
    assert((task->flags & TASK_AT_REST) && task->matrix[3][0] == 5);
    tick(task, prepare_motion);
    assert(placements == 2 && registrations == 3 && commands == 3);

    Hit hit = {0};
    prop.hits = &hit;
    prop.state = HIT_MOTION_PLAY;
    tick(task, prepare_motion);
    assert(!prop.hits && placements == 2 && registrations == 3 &&
           commands == 4);
    task->parent = 0;
    origin = 40;
    tick(task, prepare_motion);
    assert(!(task->flags & TASK_AT_REST) && task->matrix[3][0] == 45);
}

static void billboard(void)
{
    Stage3Billboard prop = {.task.parent = &effects,
                            .position.x = 8,
                            .scale.y = 2,
                            .motion = &motion};
    Task *task = &prop.task;
    placements = commands = 0;
    origin = 0;
    tick(task, update_stage3_billboard);
    tick(task, update_stage3_billboard);
    assert((task->flags & TASK_AT_REST) && task->matrix[3][0] == 8);
    assert(placements == 1 && commands == 2 && prop.frame == MOTION_STEP);
    distance_sq = PROP_DRAW_DISTANCE_SQ;
    tick(task, update_stage3_billboard);
    assert(placements == 1 && commands == 2 && prop.frame == 0);
    distance_sq = 0;
}

static void target(void)
{
    Task stage = {.id = TASK_STAGE};
    Task targets = {.id = TASK_TARGETS, .parent = &stage};
    Task area = {.parent = &targets, .update = update_target_area};
    TargetState state = {.flashing = 1};
    StageTarget target = {.task = {.parent = &area, .flags = TASK_DEFER_MATRIX},
                          .state = &state};
    Task *task = &target.task;
    placements = commands = 0;
    tick(task, update_stage_target);
    tick(task, update_stage_target);
    assert((task->flags & TASK_AT_REST) && (task->flags & TASK_DEFER_MATRIX));
    assert(placements == 1 && commands == 2 && queries == 2);
    assert(target.frame == 2 * MOTION_STEP &&
           target.flash_timer == target.frame);
    area.parent = &effects;
    origin = 19;
    queue_busy = 1;
    tick(task, update_stage_target);
    assert(!(task->flags & TASK_AT_REST) && task->matrix[3][0] == 19);
    assert(placements == 2 && queries == 2);
}

int main(void)
{
    motion_prop();
    billboard();
    target();
    return 0;
}
