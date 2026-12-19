#include <assert.h>
#include "object/area_pickup.h"
#include "stages/stage_targets.h"
#include "task/draw.h"

Task *camera_task, *alternate_camera;
Vec3 draw_offset;
int queue_paused, queue_busy, attract_playback;
Model *player_effect_models[PLAYER_EFFECT_COUNT];
Motion *player_effect_motions[PLAYER_EFFECT_COUNT];
CollisionModel *graffiti_bodies[3], small_health_body, large_health_body;
CollisionModel spray_can_body_0, spray_can_body_1;

static Model model;
static int in_range, in_view, passes, expected_mode, expected_depth;
static int pushes, depth;
static float stack[8], x, expected_x;

int njPushMatrixEx(void)
{
    ++pushes;
    stack[depth++] = x;
    return 1;
}

int njPopMatrixEx(void)
{
    assert(depth > 0);
    x = stack[--depth];
    return 1;
}

void njMultiMatrix(NinjaMatrix *dst, NinjaMatrix *src)
{
    assert(!dst);
    x += (*src)[12];
}

void translate(float dx, float dy, float dz)
{
    x += dx;
}
void njTranslateEx(Vec3 *v)
{
    x += v->x;
}
void scale_matrix(float a, float b, float c)
{
}
void njUnitMatrix(NinjaMatrix *m)
{
    assert(0);
}
void njUnitRotPortion(NinjaMatrix *m)
{
    assert(0);
}
void default_lights(void)
{
    assert(0);
}
float njScalor(Vec3 *v)
{
    return v->x;
}
Task *find_task(int id)
{
    return 0;
}

int in_range_a(float a, float b)
{
    return in_range;
}
int in_view_a(Vec3 *p)
{
    return in_view;
}
int in_view_b(Vec3 *p)
{
    return in_view;
}
float camera_distance_squared(Vec3 *p)
{
    return in_range ? 0 : 2000000;
}
float stage_reference_distance_sq(Vec3 *p)
{
    return 0;
}
TextureList *effect_texture(unsigned index)
{
    return 0;
}
CollisionBody *create_body(int mask, int accepts, int tag, CollisionModel *m)
{
    return 0;
}
void register_body(CollisionBody *body, Hit **hits, int id)
{
    assert(0);
}
void njControl3D(Uint32 flags)
{
    assert(!flags);
}
int njSetTexture(TextureList *list)
{
    return 1;
}
void njSetConstantMaterial(NJS_ARGB *m)
{
    assert(0);
}
void njSetConstantAttr(Uint32 a, Uint32 b)
{
    assert(0);
}
int target_anchor_matrix(float (**matrix)[4], TargetAnchor *a)
{
    return -1;
}

int draw_motion(Model *m, Motion *motion, float frame, int mode)
{
    assert(m == &model && mode == expected_mode && depth == expected_depth);
    assert(x == expected_x + passes * 2);
    ++passes;
    x = -1;
    return 1;
}

void njCnkSimpleDrawObject(Model *m)
{
    draw_motion(m, 0, 0, MESH_SIMPLE);
}

static void check(Task *task, TaskCallback draw, int mode, int target)
{
    TaskWork work = {
        .flags = WORK_REPEAT | WORK_FOLLOW, .offset = {4}, .secondary = {2}};
    assert(task->flags & TASK_DEFER_MATRIX);
    task->id = 42;
    task->draw = draw;
    task->matrix[3][0] = 7;
    expected_mode = mode;
    expected_depth = 1 + target;
    expected_x = 11 + 7 + (target ? 0 : 3);
    x = 11;
    pushes = passes = 0;
    in_range = 0;
    in_view = 1;
    draw_tasks(task);
    in_range = 1;
    in_view = 0;
    draw_tasks(task);
    assert(!pushes && !passes && !depth && x == 11);
    in_view = 1;
    draw_tasks(task);
    assert(passes == 1 && !depth && x == 11);

    /* The scheduler already applies the task matrix to both passes. */
    task->work = &work;
    ++expected_depth;
    expected_x += 4;
    passes = 0;
    draw_tasks(task);
    assert(passes == 2 && !depth && x == 11);
    task->work = 0;
}

int main(void)
{
    SprayCan can = {0};
    AreaPickup item = {0}, graffiti = {0};
    TargetState state = {.model = &model};
    StageTarget target = {.task = {.flags = TASK_DEFER_MATRIX},
                          .state = &state};
    for (int i = 0; i < PLAYER_EFFECT_COUNT; ++i) {
        player_effect_models[i] = &model;
    }
    init_spray_can(&can, &(SprayCanSpawn){.position = {3}});
    init_item_pickup(&item, &(HealthSpawn){.position = {3}});
    init_graffiti_pickup(&graffiti, &(GraffitiSpawn){.position = {3}});
    check(&can.task, (TaskCallback)draw_spray_can, MESH_TOON, 0);
    check(&item.task, (TaskCallback)draw_item_pickup, MESH_TOON, 0);
    check(&graffiti.task, (TaskCallback)draw_graffiti_pickup, MESH_EASY, 0);
    check(&target.task, draw_stage_target, MESH_SIMPLE, 1);
    return 0;
}
