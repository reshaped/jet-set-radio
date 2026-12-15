#include <assert.h>
#include "midpoint.h"
#include "enemy/onishima/onishima.h"
#include "enemy/turban/turban.h"
#include "enemy/vehicle/enemy_vehicle_init.h"
#include "motion/enemy_view.h"
#include "enemy/squad/parachutist_member_part.c"

static int midpoint, detail, draws;
static Model near_model, far_model;
EnemyMovement parachutist_movement, onishima_movement;
TurbanSettings turban_settings;
BoundingSphere onishima_bounds, turban_bounds;
Model *parachutist_part_models[1], *parachutist_part_model_alt;
Model *parachutist_extra_models[1], *parachutist_extra_model_alt = &far_model;
Model *onishima_model_a = &near_model, *onishima_model_c = &far_model;
Model *turban_models[1] = {&near_model}, *turban_lod_model = &far_model;
TextureList *enemy_shared_texture;
JointPoints *onishima_joint_targets;
int enemy_shadow_angle;

int port_is_midpoint(void)
{
    return midpoint;
}

int set_enemy_detail_fade(BoundingSphere *s, float near, float start, float end)
{
    return detail;
}

int set_enemy_fade(BoundingSphere *s, float start, float end)
{
    return detail;
}

void delete_task(Task *task)
{
    task->flags |= TASK_DELETE;
}

int draw_motion(Model *model, Motion *motion, float frame, int mode)
{
    ++draws;
    return 1;
}

void njCnkEasyDrawObject(Model *model)
{
    ++draws;
}

void draw_toon_object(void *object)
{
    ++draws;
}

int njSetTexture(TextureList *list)
{
    return 0;
}

int effect_target_started(TargetState *target)
{
    return 0;
}

int draw_target_effect(TargetState *target, float *frame)
{
    return 0;
}

void set_mesh_rotation(int angle)
{
}

void draw_rotated_object(Model *model)
{
    assert(0);
}

void update_motion_trail(Trail *trail, Vec3 *points, Vec3 *direction)
{
    assert(0);
}

void draw_turban_trail(Turban *enemy)
{
    assert(0);
}

int motion_render_points(Model *model, Motion *motion, float frame, int mode,
                         JointPoints **targets)
{
    assert(0);
}

void draw_directed_motion(Model *model, Motion *motion, Vec3 *points,
                          float frame)
{
    assert(0);
}

static void draw_group(Vehicle *vehicle, VehiclePart *part, Onishima *onishima,
                       Turban *turban)
{
    draw_vehicle(&vehicle->task);
    draw_vehicle_part(&part->task);
    draw_onishima(&onishima->task);
    draw_turban(&turban->task);
}

int main(void)
{
    EnemyTask owner = {.flags = ENEMY_STOP_REQUEST};
    EnemyTask first = owner, second = owner;
    VehicleRanges ranges = {0};
    VehicleGroup group = {
        .enemy = &owner, .ranges = &ranges, .remaining_parts = 1};
    Vehicle vehicle = {.group = &group};
    VehiclePart part = {.group = &group};
    Onishima onishima = {.owner = &first, .model = &near_model};
    Turban turban = {.owner = &second, .model = &near_model};

    /* a midpoint is the picture the port draws halfway between two ticks, and
     * it changes no enemy's state. a cull there marks nothing. a draw there
     * leaves the model field as it found it. only a tick's own picture retires
     * an enemy */
    midpoint = 1;
    draw_group(&vehicle, &part, &onishima, &turban);
    assert(first.flags == ENEMY_STOP_REQUEST && second.flags == first.flags);
    assert(!part.flags && !vehicle.point.flags && group.remaining_parts == 1);
    assert(!draws);
    detail = ENEMY_FADING;
    draw_group(&vehicle, &part, &onishima, &turban);
    assert(draws == 4 && onishima.model == &near_model &&
           turban.model == &near_model);
    midpoint = 0;
    draw_group(&vehicle, &part, &onishima, &turban);
    assert(draws == 8 && onishima.model == &far_model &&
           turban.model == &far_model);

    midpoint = 1;
    part.flags = vehicle.point.flags = ENEMY_HIDDEN;
    draw_vehicle(&vehicle.task);
    draw_vehicle_part(&part.task);
    assert(part.flags == ENEMY_HIDDEN && vehicle.point.flags == ENEMY_HIDDEN);
    assert(group.remaining_parts == 1);

    detail = midpoint = 0;
    draw_group(&vehicle, &part, &onishima, &turban);
    assert((first.flags & ENEMY_DEPARTED) && (second.flags & ENEMY_DEPARTED));
    assert((vehicle.point.flags & ENEMY_DEPARTED) &&
           (part.flags & ENEMY_DEPARTED));
    assert(!group.remaining_parts && draws == 8);

    EnemyMember member = {0};
    ParachutistPart loose = {
        .owner = &member, .state = PARA_PART_HOLD, .model = &near_model};
    midpoint = 1;
    draw_parachutist_member_part(&loose.task);
    assert(!loose.flags && !loose.task.flags);
    detail = ENEMY_LOW_DETAIL;
    draw_parachutist_member_part(&loose.task);
    assert(draws == 9 && loose.model == &near_model);
    detail = midpoint = 0;
    draw_parachutist_member_part(&loose.task);
    assert(loose.task.flags & TASK_DELETE);
}
