#include "enemy/enemy_groups.h"
#include "motion/angles.h"
#include "enemy/enemy_banks.h"
#include "enemy/enemy_sound.h"
#include "enemy/enemy_resources.h"
#include "enemy/vehicle/enemy_vehicle_init.h"

void setup_killer_vehicle_group(Task *task, EnemySpawn *spawn)
{
    EnemyTask *enemy = (EnemyTask *)task;
    VehicleGroup *group;
    unsigned i;
    ChainPoint *tail = 0;
    VehicleSpawn *entry = spawn->data;
    SquadActionTask *controller;

    group = (VehicleGroup *)create_task(
        task, update_vehicle_group, 0, init_vehicle_group,
        destroy_vehicle_group, sizeof(VehicleGroup), allocate_effect_id(), 0);
    controller = (SquadActionTask *)create_task(
        task, update_squad_action, 0, init_squad_action, destroy_squad_action,
        sizeof(SquadActionTask), allocate_effect_id(), 0);
    group->enemy = enemy;
    group->ranges = &killer_vehicle_ranges;
    group->remaining_parts = 0;
    controller->owner = enemy;
    controller->action = &killer_vehicle_timing;

    enemy->chain = 0;
    ++entry;
    for (i = 0; i < spawn->count - 1; ++i, ++entry) {
        int id = allocate_effect_id();
        if (entry->part == VEHICLE_SPAWN_MEMBER) {
            Vehicle *v = (Vehicle *)create_task(
                task, update_vehicle, draw_vehicle, init_killer_vehicle,
                destroy_vehicle, sizeof(Vehicle), id, 0);
            v->group = group;
            v->controller = controller;
            v->point.next = 0;
            if (!enemy->chain) {
                enemy->chain = &v->point;
            } else if (tail) {
                tail->next = &v->point;
            }
            tail = &v->point;
            tail->index = i;
            tail->goal = tail->position = entry->position;
            njMemCopy(&v->initial_rotation, &entry->rotation, sizeof(Angles));
            v->initial_rotation.y += ANGLE_HALF_TURN;
        } else {
            VehiclePart *part = (VehiclePart *)create_task(
                task, update_vehicle_part, draw_vehicle_part,
                init_killer_vehicle_part, destroy_vehicle_part,
                sizeof(VehiclePart), id, 0);
            part->position = entry->position;
            part->group = group;
            njMemCopy(&part->rotation, &entry->rotation, sizeof(Angles));
            part->rotation.y += ANGLE_HALF_TURN;
            ++group->remaining_parts;
        }
    }
    if (!enemy->chain) {
        delete_task(&controller->task);
    }
}

int select_killer_vehicle_sound(int cue, int variant)
{
    switch (cue) {
    case ENEMY_CUE_WAKE:
        return rand() / RAND_RANGE < 0.5F ? KILLER_VEHICLE_SFX_WAKE_A
                                          : KILLER_VEHICLE_SFX_WAKE_B;
    case ENEMY_CUE_AIM:
        return KILLER_VEHICLE_SFX_AIM;
    case ENEMY_CUE_ATTACK:
        return KILLER_VEHICLE_SFX_FIRE;
    case ENEMY_CUE_GROUP_ATTACK:
    case ENEMY_CUE_DISPATCH:
    case ENEMY_CUE_MOVE:
        break;
    }
    return -1;
}

#pragma opt_common_subs off
static inline void setup_killer_vehicle(Vehicle *v)
{
    v->textures = killer_texture;
    v->model = killer_vehicle;
    v->secondary = killer_vehicle_alt;
    v->motions = killer_motions;
    v->actions = killer_vehicle_actions;
    v->states = killer_vehicle_state_callbacks;
    v->started = v->state = v->last_state = VEHICLE_ANIM_IDLE;
    v->frame = 0;
    v->turn_frame = 0;
    v->action = VEHICLE_ACTION_START;
    v->point.flags = ENEMY_HIDDEN;
    v->shadow = enemy_shared_shadow;
    v->callback = killer_vehicle_callback;
    v->draw_callback = 0;
    v->point.bounds = &enemy_bounds;
    v->shared_textures = enemy_shared_texture;
    v->shared_model = enemy_shared_model_a;
    v->overlay = 0;
    v->targets = &killer_vehicle_targets;
    v->base = allocate_motion(v->model, killer_motions[0], 1);
    v->blend = allocate_motion(v->model, killer_motions[0], 1);
}

void init_killer_vehicle(Task *task)
{
    setup_killer_vehicle(VEHICLE(task));
}

void killer_vehicle_callback(Task *task)
{
}

void init_killer_vehicle_part(Task *task)
{
    VehiclePart *part = (VehiclePart *)task;

    part->textures = sedan_model_textures[0];
    part->model = sedan_models[0];
    part->secondary = sedan_model_alt;
    part->motion = 0;
    part->shadow = sedan_shadow;
    part->bounds = &sedan_bounds;
    part->flags = ENEMY_HIDDEN;
    part->initialized = 0;
    part->node = sedan_vehicle_node;
    part->collision = 0;
}
