#include "timing.h"
#include "runtime.h"
#include "motion/angles.h"
#include "enemy/patrol_car/patrol_car.h"

void adjust_vehicle_heading_patrol_car(int *angle, int target, float mix);
void update_vehicle_detail_patrol_car(PatrolCar *v);

#pragma opt_common_subs off

int vehicle_turn_angle_patrol_car(PatrolCar *v, float *last_frame)
{
    float frame;
    int angle;

    switch (v->driver->action) {
    case DRIVER_TURN_45_A:
        frame = 10;
        angle = 0x2000;
        break;
    case DRIVER_TURN_45_B:
        frame = 10;
        angle = -0x2000;
        break;
    case DRIVER_TURN_67_5_A:
        frame = 13;
        angle = 0x3000;
        break;
    case DRIVER_TURN_67_5_B:
        frame = 13;
        angle = -0x3000;
        break;
    case DRIVER_TURN_90_A:
        frame = 16;
        angle = ANGLE_QUARTER_TURN;
        break;
    case DRIVER_TURN_90_B:
        frame = 16;
        angle = -ANGLE_QUARTER_TURN;
        break;
    case DRIVER_TURN_135_A:
        frame = 21;
        angle = 0x6000;
        break;
    case DRIVER_TURN_135_B:
        frame = 21;
        angle = -0x6000;
        break;
    case DRIVER_STEER_135_A:
        frame = 21;
        angle = 0x6000;
        break;
    case DRIVER_STEER_135_B:
        frame = 21;
        angle = -0x6000;
        break;
    default:
        angle = 0;
        frame = 0;
        break;
    }
    if (last_frame) {
        *last_frame = frame;
    }
    return angle;
}

void patrol_car_start(PatrolCar *v)
{
    v->motion = patrol_car_motions[CAR_CLIP_IDLE];
    v->frame = 0;
    v->layer = patrol_car_motions[CAR_CLIP_LAYER];
    v->layer_frame = v->layer->frames * (rand() / RAND_RANGE);
    v->idle_frame = 0;
    v->blend = 0;
    v->state = CAR_WAIT;
    v->started = 0;
    v->rotation.x = v->driver->enemy->rotation.x;
    v->rotation.y = v->driver->enemy->rotation.y;
    v->rotation.z = v->driver->enemy->rotation.z;
    v->rear[0] = v->rear[1] = v->driver->enemy->position;
    v->height[0] = v->height[1] = v->driver->enemy->position.y;
    v->previous_height[0] = v->previous_height[1] =
        v->driver->enemy->position.y;
    v->rear_speed[0] = v->rear_speed[1] = 0;
    v->contacts[0].hits = v->contacts[1].hits = v->contacts[2].hits = 0;
}

void patrol_car_wait_for_activation(PatrolCar *v)
{
    if (!(v->driver->enemy->flags & ENEMY_WAIT_PATH)) {
        v->state = CAR_IDLE;
    }
}

void patrol_car_idle(PatrolCar *v)
{
    offer_enemy_sound(&v->driver->enemy->position, ENEMY_SOUND_20_ENGINE);
    if (!v->started) {
        v->motion = patrol_car_motions[CAR_CLIP_IDLE];
        v->layer = patrol_car_motions[CAR_CLIP_LAYER];
        v->frame = v->idle_frame;
        v->part = patrol_car_part_models[VEHICLE_PART_IDLE];
        ++v->started;
    } else {
        if (v->driver->enemy->flags & VEHICLE_ACCELERATING) {
            v->part_motion = patrol_car_part_motions[VEHICLE_PART_IDLE];
            advance_motion(v->part_motion, &v->part_frame, 1, MOTION_LOOP);
        } else {
            v->part_motion = 0;
        }
        /* only CAR_IDLE advances idle_frame, so the idle clip resumes where it
         * stopped */
        advance_motion(v->motion, &v->idle_frame, 1, MOTION_LOOP);
        advance_motion(v->layer, &v->layer_frame, 1, MOTION_LOOP);
        v->frame = v->idle_frame;
        v->rotation.y = v->driver->enemy->rotation.y;
    }
}

static inline void play_vehicle_sound(PatrolCar *v)
{
    if (v->sound) {
        delete_task(&v->sound->task);
    }
    v->sound = play_enemy_sound(&v->task, &v->driver->enemy->position, 0xb0004);
}

static inline void start_vehicle_detail(PatrolCar *v)
{
    v->model = patrol_car_model_detail;
    v->secondary = patrol_car_model_secondary;
    v->textures = patrol_car_texture_detail;
    v->detail = patrol_car_detail_motion;
    v->detail_frame = -1;
}

static inline void advance_vehicle_motion(PatrolCar *v)
{
    if (advance_motion(v->motion, &v->frame, 1, MOTION_CLAMP)) {
        v->driver->enemy->flags |= VEHICLE_ACTION_COMPLETE;
    }
}

void patrol_car_impact(PatrolCar *v)
{
    if (!v->started) {
        v->motion = patrol_car_motions[CAR_CLIP_IMPACT];
        v->frame = 0;
        v->driver->enemy->flags |= VEHICLE_ACTION_STARTED;
        ++v->started;
    } else {
        advance_vehicle_motion(v);
        if (v->frame == 0 || v->frame == 9) {
            play_vehicle_sound(v);
            if (v->frame == 9) {
                start_vehicle_detail(v);
            }
        }
        update_vehicle_detail_patrol_car(v);
    }
}

void patrol_car_lift(PatrolCar *v)
{
    if (!v->started) {
        v->motion = patrol_car_motions[CAR_CLIP_LIFT];
        v->frame = 0;
        v->layer = patrol_car_motions[CAR_CLIP_LAYER];
        v->driver->enemy->flags |= VEHICLE_ACTION_STARTED;
        ++v->started;
    } else {
        advance_vehicle_motion(v);
        advance_motion(v->layer, &v->layer_frame, 1, MOTION_LOOP);
        if (v->frame == 1 || v->frame == 18) {
            play_vehicle_sound(v);
        }
    }
}

#pragma opt_propagation off
void patrol_car_brake(PatrolCar *v)
{
    if (!v->started) {
        v->motion = patrol_car_motions[CAR_CLIP_BRAKE];
        v->frame = 0;
        v->layer = patrol_car_motions[CAR_CLIP_LAYER];
        v->driver->enemy->flags |= VEHICLE_ACTION_STARTED;
        ++v->started;
    } else {
        unsigned mask = VEHICLE_ACTION_COMPLETE;

        if (!(v->driver->enemy->flags & mask)) {
            advance_vehicle_motion(v);
        } else if (v->frame == 1 || v->frame == 18) {
            ++v->frame;
        }
        advance_motion(v->layer, &v->layer_frame, -0.1F, MOTION_LOOP);
        if (v->frame == 1 || v->frame == 18) {
            play_vehicle_sound(v);
            if (v->frame == 1) {
                start_vehicle_detail(v);
            }
        }
        update_vehicle_detail_patrol_car(v);
    }
}

#pragma opt_propagation on
static inline void advance_vehicle_detail(PatrolCar *v, int clip)
{
    if (!v->started) {
        v->motion = patrol_car_motions[clip];
        v->frame = 0;
        v->layer = patrol_car_motions[CAR_CLIP_LAYER];
        v->driver->enemy->flags |= VEHICLE_ACTION_STARTED;
        ++v->started;
    } else {
        advance_vehicle_motion(v);
        advance_motion(v->layer, &v->layer_frame, -0.1F, MOTION_LOOP);
        if (v->frame == 0 || v->frame == 19 || v->frame == 30) {
            play_vehicle_sound(v);
            if (v->frame == 30) {
                start_vehicle_detail(v);
            }
        }
        update_vehicle_detail_patrol_car(v);
    }
}

void patrol_car_detail_a(PatrolCar *v)
{
    advance_vehicle_detail(v, CAR_CLIP_DETAIL_A);
}

void patrol_car_detail_b(PatrolCar *v)
{
    advance_vehicle_detail(v, CAR_CLIP_DETAIL_B);
}

static inline void advance_turned_vehicle(PatrolCar *v)
{
    advance_vehicle_motion(v);
    advance_motion(v->layer, &v->layer_frame, -0.1F, MOTION_LOOP);
    if (v->frame == 16 || v->frame == 23) {
        play_vehicle_sound(v);
        if (v->frame == 23) {
            start_vehicle_detail(v);
        }
    }
    update_vehicle_detail_patrol_car(v);
}

void patrol_car_turned_a(PatrolCar *v)
{
    if (!v->started) {
        v->motion = patrol_car_motions[CAR_CLIP_TURNED_A];
        v->frame = 0;
        v->layer = patrol_car_motions[CAR_CLIP_LAYER];
        v->rotation.y += v->turn_angle;
        v->driver->enemy->flags |= VEHICLE_ACTION_STARTED;
        v->blend = 0;
        ++v->started;
    } else {
        advance_turned_vehicle(v);
    }
}

void patrol_car_turned_b(PatrolCar *v)
{
    if (!v->started) {
        v->motion = patrol_car_motions[CAR_CLIP_TURNED_B];
        v->frame = 0;
        v->layer = patrol_car_motions[CAR_CLIP_LAYER];
        v->driver->enemy->flags |= VEHICLE_ACTION_STARTED;
        v->rotation.y += v->turn_angle;
        v->blend = 0;
        ++v->started;
    } else {
        advance_turned_vehicle(v);
    }
}

static inline void finish_vehicle_turn(PatrolCar *v, int clip, int state,
                                       float sound_frame)
{
    if (!v->started) {
        v->motion = patrol_car_motions[clip];
        v->frame = 0;
        v->layer = patrol_car_motions[CAR_CLIP_LAYER];
        v->rotation.y += v->turn_angle;
        v->turn_angle = 0;
        v->blend_frame = 0;
        v->driver->enemy->flags |= VEHICLE_ACTION_STARTED;
        ++v->started;
    } else {
        if (advance_motion(v->motion, &v->frame, 1, MOTION_CLAMP)) {
            v->state = state;
            v->started = 0;
        }
        advance_motion(v->layer, &v->layer_frame, 1, MOTION_LOOP);
        if (v->frame == 0 || v->frame == sound_frame) {
            play_vehicle_sound(v);
        }
    }
}

void patrol_car_finish_turn_a(PatrolCar *v)
{
    finish_vehicle_turn(v, CAR_CLIP_FINISH_TURN_A, CAR_TURNED_A, 9);
}

void patrol_car_finish_turn_b(PatrolCar *v)
{
    finish_vehicle_turn(v, CAR_CLIP_FINISH_TURN_B, CAR_TURNED_B, 8);
}

static inline void blend_vehicle_turn(PatrolCar *v, int clip)
{
    offer_enemy_sound(&v->driver->enemy->position, ENEMY_SOUND_20_ENGINE);
    if (!v->started) {
        v->motion = patrol_car_motions[clip];
        v->frame = 0;
        v->layer = patrol_car_motions[CAR_CLIP_LAYER];
        v->rotation.y += v->turn_angle;
        v->turn_mix = 0;
        ++v->started;
    } else {
        if (advance_motion(v->motion, &v->frame, 1, MOTION_CLAMP)) {
            v->state = CAR_IDLE;
            v->started = 0;
        }
        advance_motion(v->layer, &v->layer_frame, 1, MOTION_LOOP);
        adjust_vehicle_heading_patrol_car(
            &v->rotation.y, v->driver->enemy->rotation.y, v->turn_mix);
        v->turn_mix += 1.0F / v->motion->frames;
    }
}

void patrol_car_blend_turn_a(PatrolCar *v)
{
    blend_vehicle_turn(v, CAR_CLIP_BLEND_TURN_A);
}

void patrol_car_blend_turn_b(PatrolCar *v)
{
    blend_vehicle_turn(v, CAR_CLIP_BLEND_TURN_B);
}

static inline void begin_vehicle_turn(PatrolCar *v, int clip, int part,
                                      int turn, int state)
{
    offer_enemy_sound(&v->driver->enemy->position, ENEMY_SOUND_20_ENGINE);
    if (!v->started) {
        v->motion = patrol_car_motions[clip];
        v->frame = 0;
        v->layer = patrol_car_motions[CAR_CLIP_LAYER];
        v->turn_angle = vehicle_turn_angle_patrol_car(v, &v->last_frame);
        v->turn = v->driver->action;
        v->part = patrol_car_part_models[part];
        v->part_motion = patrol_car_part_motions[part];
        v->part_frame = 0;
        if (part == VEHICLE_PART_B && !v->turn_sound) {
            v->turn_sound = play_enemy_sound(
                &v->task, &v->driver->enemy->position, 0xb0006);
        }
        ++v->started;
    } else {
        int clamp;
        if (part == VEHICLE_PART_A && !v->turn_sound) {
            v->turn_sound = play_enemy_sound(
                &v->task, &v->driver->enemy->position, 0xb0006);
        }

        clamp = 1;
        if (advance_motion_range(v->motion, &v->frame, 1, clamp, 0,
                                 v->last_frame) &&
            v->turn == turn) {
            v->state = state;
        }
        advance_motion(v->layer, &v->layer_frame, 1, MOTION_LOOP);
        advance_motion(v->part_motion, &v->part_frame, 1,
                       part == VEHICLE_PART_B ? MOTION_CLAMP : MOTION_LOOP);
    }
}

void patrol_car_begin_turn_a(PatrolCar *v)
{
    begin_vehicle_turn(v, CAR_CLIP_BEGIN_TURN_A, VEHICLE_PART_A,
                       DRIVER_STEER_135_A, CAR_TURNED_B);
}

void patrol_car_begin_turn_b(PatrolCar *v)
{
    begin_vehicle_turn(v, CAR_CLIP_BEGIN_TURN_B, VEHICLE_PART_B,
                       DRIVER_STEER_135_B, CAR_TURNED_A);
}

void patrol_car_complete(PatrolCar *v)
{
    if (!v->started) {
        v->motion = patrol_car_motions[CAR_CLIP_IDLE];
        v->frame = v->idle_frame;
        v->driver->enemy->flags |= VEHICLE_ACTION_COMPLETE;
        ++v->started;
        play_vehicle_sound(v);
    }
}

void adjust_vehicle_heading_patrol_car(int *angle, int target, float mix)
{
    *angle = (short)(target - *angle) * mix + *angle;
}

void update_vehicle_detail_patrol_car(PatrolCar *v)
{
    if (v->detail) {
        if (v->detail_frame == 0) {
            Vec3 *positions = v->motion->tracks[1].positions;
            unsigned i;

            v->model = patrol_car_model_detail;
            v->secondary = patrol_car_model_secondary;
            i = (unsigned)v->frame;
            v->detail_position = *vec_at(positions, i);
            v->detail_position.y = 0;
        }
        v->detail_position.y -= DETAIL_FALL_SPEED;
        if (v->detail_frame < v->detail->frames - 1) {
            ++v->detail_frame;
        }
        if (v->detail_position.y < -DETAIL_FALL_DEPTH) {
            v->detail = 0;
        }
    }
}
