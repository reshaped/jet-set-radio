#include "enemy/enemy_banks.h"
#include "motion/angles.h"
#include "enemy/enemy_sound.h"
#include "enemy/enemy_resources.h"
#include "enemy/vehicle/enemy_vehicle_init.h"

void setup_parachutist_vehicle_group(Task *task, EnemySpawn *spawn)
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
    group->ranges = &parachutist_vehicle_ranges;
    group->remaining_parts = 0;
    controller->owner = enemy;
    controller->action = &parachutist_vehicle_timing;

    enemy->chain = 0;
    ++entry;
    for (i = 0; i < spawn->count - 1; ++i, ++entry) {
        VehiclePart *part;
        int id = allocate_effect_id();
        Vehicle *v = (Vehicle *)create_task(
            task, update_vehicle, draw_vehicle, init_parachutist_vehicle,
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
        id = allocate_effect_id();
        part = (VehiclePart *)create_task(
            task, update_vehicle_part, draw_vehicle_part,
            init_parachutist_vehicle_part, destroy_vehicle_part,
            sizeof(VehiclePart), id, 0);
        part->position = entry->position;
        part->group = group;
        njMemCopy(&part->rotation, &entry->rotation, sizeof(Angles));
        part->rotation.y += ANGLE_HALF_TURN;
        /* the part draws the member's base, which animate_vehicle bakes */
        part->motion = v->base;
        ++group->remaining_parts;
    }
}

int select_parachutist_vehicle_sound(int cue, int variant)
{
    switch (cue) {
    case ENEMY_CUE_WAKE:
        return rand() / RAND_RANGE < 0.5F ? PARACHUTIST_VEHICLE_SFX_WAKE_A
                                          : PARACHUTIST_VEHICLE_SFX_WAKE_B;
    case ENEMY_CUE_AIM:
        return PARACHUTIST_VEHICLE_SFX_AIM;
    case ENEMY_CUE_ATTACK:
        return PARACHUTIST_VEHICLE_SFX_FIRE;
    case ENEMY_CUE_MOVE:
        if (variant == 1) {
            return ENEMY_SFX_MOVE_SOLO;
        }
        if (variant <= 3) {
            return ENEMY_SFX_MOVE_SMALL;
        }
        return ENEMY_SFX_MOVE_LARGE;
    case ENEMY_CUE_AIRBORNE:
        return PARACHUTIST_VEHICLE_SFX_AIRBORNE;
    default:
        return -1;
    }
}

#pragma opt_common_subs off
static inline void setup_parachutist_vehicle(Vehicle *v)
{
    v->textures = parachutist_texture;
    v->model = parachutist_models[0];
    v->secondary = parachutist_model_alt;
    v->motions = parachutist_motions;
    v->actions = parachutist_vehicle_actions;
    v->states = parachutist_vehicle_state_callbacks;
    v->started = v->state = v->last_state = VEHICLE_ANIM_IDLE;
    v->frame = 0;
    v->turn_frame = 0;
    v->action = VEHICLE_ACTION_START;
    v->point.flags = ENEMY_HIDDEN | MEMBER_CAN_ATTACK;
    v->shadow = enemy_shared_shadow;
    v->callback = 0;
    v->draw_callback = 0;
    v->point.bounds = &parachutist_vehicle_bounds;
    v->shared_textures = enemy_shared_texture;
    v->shared_model = enemy_shared_model_a;
    v->overlay = 0;
    v->targets = &parachutist_vehicle_targets;
    v->base = allocate_motion(v->model, parachutist_motions[0], 1);
    v->blend = allocate_motion(v->model, parachutist_motions[0], 1);
}

void init_parachutist_vehicle(Task *task)
{
    setup_parachutist_vehicle(VEHICLE(task));
}

void init_parachutist_vehicle_part(Task *task)
{
    VehiclePart *part = (VehiclePart *)task;

    part->model = parachutist_detail_models[0];
    part->secondary = parachutist_detail_alt;
    part->motion = 0;
    part->textures = parachutist_texture;
    part->frame = 0;
    part->bounds = &parachutist_vehicle_bounds;
    part->shadow = 0;
    part->flags = ENEMY_HIDDEN;
    part->initialized = 0;
    part->node = 0;
    part->collision = 0;
}
