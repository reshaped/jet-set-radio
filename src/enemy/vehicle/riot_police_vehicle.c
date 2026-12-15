#include "enemy/enemy_banks.h"
#include "motion/angles.h"
#include "enemy/enemy_resources.h"
#include "enemy/vehicle/enemy_vehicle_init.h"
#include "enemy/enemy_groups.h"
#include "enemy/vehicle/maneuver.h"

void setup_riot_police_vehicle_group(Task *task, EnemySpawn *spawn)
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
    group->ranges = &riot_police_vehicle_ranges;
    group->remaining_parts = 0;
    controller->owner = enemy;
    controller->action = &riot_police_vehicle_timing;

    enemy->chain = 0;
    ++entry;
    for (i = 0; i < spawn->count - 1; ++i, ++entry) {
        int id = allocate_effect_id();
        if (entry->part == VEHICLE_SPAWN_MEMBER) {
            Vehicle *v = (Vehicle *)create_task(
                task, update_vehicle, draw_vehicle, init_riot_police_vehicle,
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
            VehiclePart *part = (VehiclePart *)create_task_with_arg(
                task, update_vehicle_part, draw_vehicle_part,
                init_riot_police_vehicle_part, destroy_vehicle_part,
                sizeof(VehiclePart), id, (void *)entry->part, 0);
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

#pragma opt_common_subs off
static inline void setup_riot_police_vehicle(Vehicle *v)
{
    v->textures = riot_police_texture;
    v->model = riot_police_vehicle;
    v->secondary = riot_police_vehicle_alt;
    v->motions = riot_police_vehicle_motions;
    v->actions = riot_police_vehicle_actions;
    v->states = riot_police_vehicle_state_callbacks;
    v->started = v->state = v->last_state = VEHICLE_ANIM_IDLE;
    v->frame = 0;
    v->turn_frame = 0;
    v->action = VEHICLE_ACTION_START;
    v->point.flags = ENEMY_HIDDEN;
    v->shadow = enemy_shared_shadow;
    v->callback = riot_police_vehicle_callback;
    v->draw_callback = 0;
    v->point.bounds = &enemy_bounds;
    v->shared_textures = enemy_shared_texture;
    v->shared_model = enemy_shared_model_c;
    v->overlay = 0;
    v->targets = &riot_police_vehicle_targets;
    v->base = allocate_motion(v->model, riot_police_motions[0], 1);
    v->blend = allocate_motion(v->model, riot_police_motions[0], 1);
}

void init_riot_police_vehicle(Task *task)
{
    setup_riot_police_vehicle(VEHICLE(task));
}

void riot_police_vehicle_callback(Task *task)
{
}

static inline void setup_riot_police_vehicle_part(VehiclePart *part, void *arg)
{
    if ((int)arg == VEHICLE_SPAWN_PATROL_CAR) {
        part->textures = patrol_car_model_textures[0];
        part->model = patrol_car_models[0];
        part->secondary = patrol_car_model_alt;
        part->motion = patrol_car_motions[CAR_CLIP_ROADBLOCK];
        part->shadow = patrol_car_shadow;
        part->bounds = &patrol_car_bounds;
        part->node = patrol_car_trail_node;
        part->collision = 0;
        patrol_car_trail.textures = patrol_car_model_textures[0];
        part->front =
            create_motion_trail(VEHICLE_PART_TRAIL_SAMPLES, &patrol_car_trail);
        part->front_offsets = riot_police_vehicle_trail_offsets;
    } else {
        part->textures = patrol_car_extra_texture;
        part->model = patrol_car_extra_models[0];
        part->secondary = patrol_car_extra_alt;
        part->motion = patrol_car_extra_motion;
        part->shadow = patrol_car_extra_shadow;
        part->bounds = &riot_police_vehicle_bounds;
        part->node = patrol_car_extra_node;
        part->collision = 0;
        patrol_car_trail.textures = patrol_car_model_textures[0];
        part->front =
            create_motion_trail(VEHICLE_PART_TRAIL_SAMPLES, &patrol_car_trail);
        part->front_offsets = riot_police_vehicle_front_trail_offsets;
        part->rear =
            create_motion_trail(VEHICLE_PART_TRAIL_SAMPLES, &patrol_car_trail);
        part->rear_offsets = riot_police_vehicle_rear_trail_offsets;
    }
    part->flags = ENEMY_HIDDEN;
    part->initialized = 0;
}

void init_riot_police_vehicle_part(Task *task, void *arg)
{
    setup_riot_police_vehicle_part((VehiclePart *)task, arg);
}
