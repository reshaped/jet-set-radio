#include "enemy/enemy_resources.h"
#include "motion/vector.h"
#include "enemy/vehicle/enemy_vehicle_init.h"
#include "enemy/enemy_groups.h"
#include "enemy/vehicle/maneuver.h"

#pragma opt_common_subs off
static inline void setup_vehicle(Vehicle *v)
{
    v->textures = police_texture;
    v->model = police_vehicle;
    v->secondary = police_vehicle_alt;
    v->motions = police_vehicle_motions;
    v->actions = vehicle_actions;
    v->states = vehicle_state_callbacks;
    v->started = v->state = v->last_state = VEHICLE_ANIM_IDLE;
    v->frame = 0;
    v->turn_frame = 0;
    v->action = VEHICLE_ACTION_START;
    v->point.flags = ENEMY_HIDDEN;
    v->shadow = enemy_shared_shadow;
    v->callback = vehicle_callback;
    v->draw_callback = 0;
    v->point.bounds = &enemy_bounds;
    v->shared_textures = enemy_shared_texture;
    v->shared_model = enemy_shared_model_a;
    v->overlay = 0;
    v->targets = &vehicle_joint_targets;
    v->base = allocate_motion(v->model, police_motions[0], 1);
    v->blend = allocate_motion(v->model, police_motions[0], 1);
}

void init_vehicle(Task *task)
{
    setup_vehicle(VEHICLE(task));
}

/* @bug update_vehicle runs this after animate_vehicle. on the tick an
 * attack request sets the member's state to VEHICLE_ANIM_READY,
 * vehicle_motion_ready has already picked its clip from the facing
 * the last volley set. facing starts at 0 from create_task, which picks
 * VEHICLE_CLIP_READY, so the first volley always gets that clip */
void vehicle_callback(Task *task)
{
    if (VEHICLE(task)->action == VEHICLE_ACTION_LOAD_TIMING) {
        update_vehicle_facing(task);
    }
}

static inline void setup_vehicle_part(VehiclePart *part, void *arg)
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
        part->front_offsets = vehicle_trail_offsets;
    } else {
        part->textures = patrol_car_extra_texture;
        part->model = patrol_car_extra_models[0];
        part->secondary = patrol_car_extra_alt;
        part->motion = patrol_car_extra_motion;
        part->shadow = patrol_car_extra_shadow;
        part->bounds = &vehicle_bounds;
        part->node = patrol_car_extra_node;
        part->collision = 0;
        patrol_car_trail.textures = patrol_car_model_textures[0];
        part->front =
            create_motion_trail(VEHICLE_PART_TRAIL_SAMPLES, &patrol_car_trail);
        part->front_offsets = vehicle_front_trail_offsets;
        part->rear =
            create_motion_trail(VEHICLE_PART_TRAIL_SAMPLES, &patrol_car_trail);
        part->rear_offsets = vehicle_rear_trail_offsets;
    }
    part->flags = ENEMY_HIDDEN;
    part->initialized = 0;
}

void init_vehicle_part(Task *task, void *arg)
{
    setup_vehicle_part((VehiclePart *)task, arg);
}

void update_vehicle_facing(Task *task)
{
    if (vector_dot(&VEHICLE(task)->group->direction,
                   &VEHICLE(task)->direction) < 0.0F) {
        VEHICLE(task)->facing = 0;
    } else {
        VEHICLE(task)->facing = 1;
    }
}
