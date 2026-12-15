#include "runtime.h"
#include "motion/angles.h"
#include "enemy/police_bike/police_bike.h"

void adjust_vehicle_heading_police_bike(int *angle, int target, float mix);
void update_vehicle_detail_police_bike(PoliceBike *v);

#pragma opt_common_subs off

int vehicle_turn_angle_police_bike(PoliceBike *v, float *last_frame)
{
    float frame;
    int angle;

    switch (v->driver->action) {
    case DRIVER_TURN_45_A:
        frame = 7;
        angle = 0x2000;
        break;
    case DRIVER_TURN_45_B:
        frame = 7;
        angle = -0x2000;
        break;
    case DRIVER_TURN_67_5_A:
        frame = 10;
        angle = 0x3000;
        break;
    case DRIVER_TURN_67_5_B:
        frame = 10;
        angle = -0x3000;
        break;
    case DRIVER_TURN_90_A:
        frame = 13;
        angle = ANGLE_QUARTER_TURN;
        break;
    case DRIVER_TURN_90_B:
        frame = 13;
        angle = -ANGLE_QUARTER_TURN;
        break;
    case DRIVER_TURN_135_A:
        frame = 19;
        angle = 0x6000;
        break;
    case DRIVER_TURN_135_B:
        frame = 19;
        angle = -0x6000;
        break;
    case DRIVER_STEER_135_A:
        frame = 19;
        angle = 0x6000;
        break;
    case DRIVER_STEER_135_B:
        frame = 19;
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

void police_bike_start(PoliceBike *v)
{
    v->motion = police_bike_motions[BIKE_CLIP_IDLE];
    v->frame = 0;
    v->layer = police_bike_motions[BIKE_CLIP_LAYER];
    v->layer_frame = v->layer->frames * (rand() / RAND_RANGE);
    v->idle_frame = 0;
    v->blend = 0;
    v->state = BIKE_WAIT;
    v->started = 0;
    v->rotation.y = v->driver->enemy->rotation.y;
    v->rear = v->driver->enemy->position;
    v->height = v->driver->enemy->position.y;
}

void police_bike_wait_for_activation(PoliceBike *v)
{
    if (!(v->driver->enemy->flags & ENEMY_WAIT_PATH)) {
        v->state = BIKE_IDLE;
    }
}

void police_bike_idle(PoliceBike *v)
{
    offer_enemy_sound(&v->driver->enemy->position, ENEMY_SOUND_22_ENGINE);
    if (!v->started) {
        v->motion = police_bike_motions[BIKE_CLIP_IDLE];
        v->layer = police_bike_motions[BIKE_CLIP_LAYER];
        v->frame = v->idle_frame;
        v->part = police_bike_part_models[VEHICLE_PART_IDLE];
        ++v->started;
    } else {
        if (v->driver->enemy->flags & VEHICLE_ACCELERATING) {
            v->part_motion = police_bike_part_motions[VEHICLE_PART_IDLE];
            advance_motion(v->part_motion, &v->part_frame, 1, MOTION_LOOP);
        } else {
            v->part_motion = 0;
        }
        /* only BIKE_IDLE advances idle_frame, so the idle clip resumes where it
         * stopped */
        advance_motion(v->motion, &v->idle_frame, 1, MOTION_LOOP);
        advance_motion(v->layer, &v->layer_frame, 1, MOTION_LOOP);
        v->frame = v->idle_frame;
        v->rotation.y = v->driver->enemy->rotation.y;
    }
}

static inline void play_vehicle_sound(PoliceBike *v)
{
    if (v->sound) {
        delete_task(&v->sound->task);
    }
    v->sound = play_enemy_sound(&v->task, &v->driver->enemy->position, 0xc0000);
}

static inline void impact_motion(PoliceBike *v, int clip, int turn)
{
    if (!v->started) {
        v->motion = police_bike_motions[clip];
        v->frame = 0;
        v->layer = 0;
        if (turn) {
            v->rotation.y += v->turn_angle;
        }
        ++v->started;
    } else if (advance_motion(v->motion, &v->frame, 1, MOTION_CLAMP)) {
        v->driver->enemy->flags |= VEHICLE_ACTION_COMPLETE;
    }
}

void police_bike_impact_a(PoliceBike *v)
{
    if (v->frame == 1 || v->frame == 21 || v->frame == 32) {
        play_vehicle_sound(v);
        if (v->frame == 32) {
            update_vehicle_detail_police_bike(v);
        }
    }
    impact_motion(v, BIKE_CLIP_IMPACT_A, 0);
}

void police_bike_impact_b(PoliceBike *v)
{
    if (v->frame == 15 || v->frame == 27 || v->frame == 37) {
        play_vehicle_sound(v);
        if (v->frame == 27) {
            update_vehicle_detail_police_bike(v);
        }
    }
    impact_motion(v, BIKE_CLIP_IMPACT_B, 0);
}

void police_bike_impact_c(PoliceBike *v)
{
    if (v->frame == 1 || v->frame == 16 || v->frame == 22) {
        play_vehicle_sound(v);
        if (v->frame == 16) {
            update_vehicle_detail_police_bike(v);
        }
    }
    impact_motion(v, BIKE_CLIP_IMPACT_C, 0);
}

void police_bike_impact_d(PoliceBike *v)
{
    if (v->frame == 1 || v->frame == 16 || v->frame == 22) {
        play_vehicle_sound(v);
        if (v->frame == 16) {
            update_vehicle_detail_police_bike(v);
        }
    }
    impact_motion(v, BIKE_CLIP_IMPACT_D, 0);
}

void police_bike_turn_impact_a(PoliceBike *v)
{
    if (v->frame == 14) {
        play_vehicle_sound(v);
        update_vehicle_detail_police_bike(v);
    }
    impact_motion(v, BIKE_CLIP_TURN_IMPACT_A, 1);
}

void police_bike_turn_impact_b(PoliceBike *v)
{
    if (v->frame == 14) {
        play_vehicle_sound(v);
        update_vehicle_detail_police_bike(v);
    }
    impact_motion(v, BIKE_CLIP_TURN_IMPACT_B, 1);
}

static inline void blend_vehicle_turn(PoliceBike *v, int clip)
{
    offer_enemy_sound(&v->driver->enemy->position, ENEMY_SOUND_22_ENGINE);
    if (!v->started) {
        v->motion = police_bike_motions[clip];
        v->frame = 0;
        v->layer = police_bike_motions[BIKE_CLIP_LAYER];
        v->rotation.y += v->turn_angle;
        v->turn_mix = 0;
        ++v->started;
    } else {
        if (advance_motion(v->motion, &v->frame, 1, MOTION_CLAMP)) {
            v->state = BIKE_IDLE;
            v->started = 0;
        }
        advance_motion(v->layer, &v->layer_frame, 1, MOTION_LOOP);
        adjust_vehicle_heading_police_bike(
            &v->rotation.y, v->driver->enemy->rotation.y, v->turn_mix);
        v->turn_mix += 1.0F / v->motion->frames;
    }
}

void police_bike_blend_turn_a(PoliceBike *v)
{
    blend_vehicle_turn(v, BIKE_CLIP_BLEND_TURN_A);
}

void police_bike_blend_turn_b(PoliceBike *v)
{
    blend_vehicle_turn(v, BIKE_CLIP_BLEND_TURN_B);
}

static inline void begin_vehicle_turn(PoliceBike *v, int clip, int part,
                                      int turn, int state)
{
    offer_enemy_sound(&v->driver->enemy->position, ENEMY_SOUND_22_ENGINE);
    if (!v->started) {
        v->motion = police_bike_motions[clip];
        v->frame = 0;
        v->layer = police_bike_motions[BIKE_CLIP_LAYER];
        v->turn_angle = vehicle_turn_angle_police_bike(v, &v->last_frame);
        v->turn = v->driver->action;
        v->part = police_bike_part_models[part];
        v->part_motion = police_bike_part_motions[part];
        v->part_frame = 0;
        ++v->started;
    } else {
        int clamp;
        if (!v->turn_sound) {
            v->turn_sound = play_enemy_sound(
                &v->task, &v->driver->enemy->position, 0xc0002);
        }

        clamp = 1;
        if (advance_motion_range(v->motion, &v->frame, 1, clamp, 0,
                                 v->last_frame) &&
            v->turn == turn) {
            v->state = state;
        }
        advance_motion(v->layer, &v->layer_frame, 1, MOTION_LOOP);
        advance_motion(v->part_motion, &v->part_frame, 1, MOTION_LOOP);
    }
}

void police_bike_begin_turn_a(PoliceBike *v)
{
    begin_vehicle_turn(v, BIKE_CLIP_BEGIN_TURN_A, VEHICLE_PART_A,
                       DRIVER_STEER_135_A, BIKE_TURN_IMPACT_B);
}

void police_bike_begin_turn_b(PoliceBike *v)
{
    begin_vehicle_turn(v, BIKE_CLIP_BEGIN_TURN_B, VEHICLE_PART_B,
                       DRIVER_STEER_135_B, BIKE_TURN_IMPACT_A);
}

static inline void play_vehicle_pose(PoliceBike *v, int clip, int clamp,
                                     int next)
{
    offer_enemy_sound(&v->driver->enemy->position, ENEMY_SOUND_22_ENGINE);
    if (!v->started) {
        v->motion = police_bike_motions[clip];
        v->frame = 0;
        v->layer = police_bike_motions[BIKE_CLIP_LAYER];
        ++v->started;
    } else {
        if (advance_motion(v->motion, &v->frame, 1, clamp) && next) {
            v->state = next;
        }
        advance_motion(v->layer, &v->layer_frame, 1, MOTION_LOOP);
        v->rotation.y = v->driver->enemy->rotation.y;
    }
}

void police_bike_pose_hold(PoliceBike *v)
{
    play_vehicle_pose(v, BIKE_CLIP_POSE_HOLD, MOTION_CLAMP, 0);
}

void police_bike_pose_start(PoliceBike *v)
{
    play_vehicle_pose(v, BIKE_CLIP_POSE_START, MOTION_CLAMP, BIKE_POSE_LOOP);
}

void police_bike_pose_loop(PoliceBike *v)
{
    play_vehicle_pose(v, BIKE_CLIP_POSE_LOOP, MOTION_LOOP, 0);
}

void police_bike_pose_finish(PoliceBike *v)
{
    play_vehicle_pose(v, BIKE_CLIP_POSE_FINISH, MOTION_CLAMP, BIKE_IDLE);
}

void adjust_vehicle_heading_police_bike(int *angle, int target, float mix)
{
    if (fabs((double)(*angle - target)) > (double)ANGLE_HALF_TURN) {
        if (target >= 0) {
            target -= ANGLE_FULL_TURN;
        } else {
            target += ANGLE_FULL_TURN;
        }
    }
    *angle = (target - *angle) * mix + *angle;
}

void update_vehicle_detail_police_bike(PoliceBike *v)
{
    v->model = police_bike_model_detail;
    v->secondary = police_bike_model_secondary;
    v->textures = police_bike_texture_detail;
}
