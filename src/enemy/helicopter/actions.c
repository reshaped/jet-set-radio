#include "timing.h"
#include "player/player.h"
#include "runtime.h"
#include "enemy/enemy_tracking.h"
#include "draw/matrix.h"
#include "motion/angles.h"
#include "motion/vector.h"
#include "enemy/helicopter/helicopter.h"
#include "stages/group.h"
#include "task/pool.h"
#include "effect/pulse.h"

#define PLAYER(v) ((v)->enemy->player)
#define STEP(v) ((v)->step & 0xffU)

/* helicopter_land lowers the helicopter once part_frame[0], the fading
 * part's ticks, reaches this */
#define LANDING_TICK 56

/* each pulse lasts until the helicopter is removed, collides with
 * nothing, and grows to PULSE_SCALE */
#define PULSE_SCALE 2

void helicopter_wait_for_path(Helicopter *v)
{
    if (v->variant == HELICOPTER_HIGH_ALTITUDE ||
        poll_enemy_trigger(v->enemy)) {
        v->enemy->flags &= ~ENEMY_HIDDEN;
        v->enemy->flags &= ~ENEMY_WAIT_PATH;
        v->action = HELICOPTER_FOLLOW_ROUTE;
    }
}

void helicopter_select_stop(Helicopter *v)
{
    v->phase = 0;
    v->ticks = 0;
    if (v->enemy->flags & ENEMY_TARGET_COMPLETE) {
        find_helicopter_stop(v);
        next_helicopter_stop(v);
        v->action = HELICOPTER_APPROACH_STOP;
    } else {
        next_helicopter_point(v);
        if (v->enemy->flags & HELICOPTER_AT_NEAREST_POINT) {
            v->action = HELICOPTER_BRAKE_FOR_TURN;
        } else {
            v->action = HELICOPTER_FOLLOW_ROUTE;
            v->previous_yaw = v->enemy->rotation.y;
            v->tilt = 0;
        }
    }
}

void helicopter_follow_route(Helicopter *v)
{
    if (move_helicopter(v)) {
        if (can_aim_helicopter(v)) {
            v->action = HELICOPTER_APPROACH_PLAYER;
        } else {
            v->action = HELICOPTER_SELECT_STOP;
        }
        return;
    }
    v->enemy->distance =
        njDistanceP2P(&v->enemy->position, &PLAYER(v)->position);
    v->player_ahead = helicopter_player_ahead(v);
    if ((v->enemy->flags & HELICOPTER_LOCK_DIRECTION) &&
        v->enemy->distance <= v->movement->descent_range && v->player_ahead) {
        v->action = HELICOPTER_START_DESCENT;
        v->step = HELICOPTER_ANIM_START_DESCENT;
    } else if (fabs((double)signed_angle_difference(
                   v->enemy->rotation.y, v->yaw)) > v->movement->tilt_limit) {
        v->action = HELICOPTER_BRAKE;
    }
}

void helicopter_brake(Helicopter *v)
{
    v->enemy->speed -= v->movement->speed_step;
    if (v->enemy->speed <= 0) {
        v->enemy->speed = 0;
        v->action = HELICOPTER_TURN;
    }
    advance_helicopter(v);
    v->enemy->rotation.x =
        step_angle(v->enemy->rotation.x, 0, v->movement->tilt_step);
    v->enemy->rotation.z =
        step_angle(v->enemy->rotation.z, 0, v->movement->tilt_step);
}

void helicopter_turn(Helicopter *v)
{
    v->enemy->rotation.x =
        step_angle(v->enemy->rotation.x, 0, v->movement->tilt_step);
    v->enemy->rotation.y =
        step_angle(v->enemy->rotation.y, v->yaw, v->movement->tilt_step);
    v->enemy->rotation.z =
        step_angle(v->enemy->rotation.z, 0, v->movement->tilt_step);
    if (v->enemy->rotation.y == v->yaw) {
        if (v->enemy->flags & ENEMY_TARGET_COMPLETE) {
            v->action = HELICOPTER_APPROACH_STOP;
        } else {
            v->action = HELICOPTER_FOLLOW_ROUTE;
        }
        v->previous_yaw = v->enemy->rotation.y;
        v->tilt = 0;
    }
}

void helicopter_approach_player(Helicopter *v)
{
    if (v->enemy->speed > 0) {
        v->enemy->speed -= v->movement->speed_step;
        if (v->enemy->speed <= 0) {
            v->enemy->speed = 0;
        }
        advance_helicopter(v);
        v->enemy->rotation.x =
            step_angle(v->enemy->rotation.x, 0, v->movement->tilt_step);
    } else {
        enemy_marker_requested = 1;
        v->enemy->target = &PLAYER(v)->position;
        if (turn_helicopter(v)) {
            v->action = HELICOPTER_TRACK_PLAYER;
            v->joint_index = 0;
            v->count = v->movement->count;
            v->ticks = 0;
        }
    }
}

#pragma opt_common_subs off

void helicopter_track_player(Helicopter *v)
{
    Vec3 targets[2];

    enemy_marker_requested = 1;
    turn_helicopter(v);
    v->enemy->rotation.x =
        step_angle(v->enemy->rotation.x, 0, v->movement->tilt_step);
    if (!can_aim_helicopter(v)) {
        v->cooldown = v->movement->interval;
        v->action = HELICOPTER_SELECT_STOP;
        return;
    }
    if (--v->ticks > 0) {
        return;
    }
    njPushMatrixEx();
    njTranslateEx(&v->enemy->position);
    rotate_y(v->enemy->rotation.y);
    rotate_x(-v->enemy->rotation.x);
    rotate_z(-v->enemy->rotation.z);
    motion_points(v->model, v->baked, 0,
                  &helicopter_joint0_targets[v->joint_index]);
    njPopMatrixEx();
    if (v->extra_sound) {
        delete_task(&v->extra_sound->task);
    }
    if (v->variant == HELICOPTER_STANDARD) {
        v->extra_sound = play_enemy_sound(&v->task, &v->enemy->position,
                                          HELICOPTER_SFX_SHOTS);
    } else {
        v->extra_sound = play_enemy_sound(&v->task, &v->enemy->position,
                                          HEAVY_HELICOPTER_SFX_SHOTS);
    }
    helicopter_target_points(v, targets);
    create_helicopter_effect(v,
                             &helicopter_joint0_targets[v->joint_index]->dst[0],
                             &targets[0], v->variant);
    create_helicopter_effect(v,
                             &helicopter_joint0_targets[v->joint_index]->dst[1],
                             &targets[1], v->variant);
    if (--v->count <= 0) {
        v->cooldown = v->movement->interval;
        v->action = HELICOPTER_SELECT_STOP;
    } else {
        short joint = ++v->joint_index;
        v->joint_index = joint % HELICOPTER_JOINT0_TARGETS;
        v->ticks = v->movement->duration;
    }
}

void helicopter_start_descent(Helicopter *v)
{
    if (descend_helicopter(v)) {
        next_helicopter_point(v);
    }
    v->enemy->rotation.x =
        step_angle(v->enemy->rotation.x, 0, v->movement->tilt_step);
    if (STEP(v) != HELICOPTER_ANIM_START_DESCENT) {
        v->action = HELICOPTER_DESCEND;
    }
}

void helicopter_descend(Helicopter *v)
{
    if (descend_helicopter(v)) {
        next_helicopter_point(v);
    }
    v->enemy->rotation.x = 0;
    if (!(v->enemy->flags & HELICOPTER_LOCK_DIRECTION)) {
        v->action = HELICOPTER_RESUME_ROUTE;
        v->step = HELICOPTER_ANIM_FINISH_DESCENT;
        v->velocity.y = 1;
    }
}

void helicopter_resume_route(Helicopter *v)
{
    advance_helicopter(v);
    v->enemy->rotation.x = 0;
    if (STEP(v) != HELICOPTER_ANIM_FINISH_DESCENT) {
        v->action = HELICOPTER_SELECT_STOP;
        v->hits = 0;
    }
}

void helicopter_approach_stop(Helicopter *v)
{
    if (move_helicopter(v)) {
        next_helicopter_stop(v);
    }
    v->enemy->distance =
        njDistanceP2P(&v->enemy->position, &PLAYER(v)->position);
    if (fabs((double)signed_angle_difference(v->enemy->rotation.y, v->yaw)) >
        v->movement->tilt_limit) {
        v->action = HELICOPTER_BRAKE;
    } else if (v->enemy->flags & HELICOPTER_STOP_AHEAD) {
        v->action = HELICOPTER_PREPARE_LANDING;
    }
}

void helicopter_prepare_landing(Helicopter *v)
{
    if (approach_helicopter_landing(v)) {
        v->action = HELICOPTER_LAND;
        v->enemy->flags |= HELICOPTER_DRAW_PARTS;
        v->draw = draw_helicopter_parts;
        v->step = HELICOPTER_ANIM_FADE_PART;
        v->enemy->speed = 0;
        v->enemy->flags &= ~(ENEMY_AIRBORNE | HELICOPTER_CONTACT);
        free_body(v->body);
        v->body = create_body(32, 1, 0, &helicopter_right_model);
        free_body(v->model_body);
        v->model_body = create_body(32, 1, 0, &helicopter_left_model);
    }
}

void helicopter_land(Helicopter *v)
{
    if (v->part_frame[0] >= LANDING_TICK && land_helicopter(v)) {
        v->action = HELICOPTER_START_PULSES;
        v->step = HELICOPTER_ANIM_FADE_PARTS;
        v->ticks = 0;
        v->pulse_index = 0;
        v->part_frame[0] = v->part_fade[0] = 0;
        v->bounds = &helicopter_alternate_bounds;
    }
}

static inline void emit_pulse(Helicopter *v)
{
    Vec3 point;
    int i;

    v->ticks = 0;
    njPushMatrixEx();
    njTranslateEx(&v->enemy->position);
    rotate_y(v->enemy->rotation.y);
    i = v->pulse_index++;
    /* &helicopter_pulse_points[i], spelled in bytes */
    transform_point((Vec3 *)((char *)helicopter_pulse_points +
                             (((i << 1) + (unsigned)i) * 4)),
                    &point);
    create_pulse(&v->task, &point, -1, 0, PULSE_SCALE);
    njPopMatrixEx();
}

void helicopter_start_pulses(Helicopter *v)
{
    if (STEP(v) != HELICOPTER_ANIM_FADE_PARTS) {
        v->action = HELICOPTER_EMIT_PULSES;
        ((EnemyGroup *)v->enemy->task.parent)->flags |= ENEMY_GROUP_SIGNAL;
    }
    if (++v->ticks > GAME_TICKS_PER_SECOND * 0.3F &&
        v->pulse_index < HELICOPTER_PULSE_POINTS) {
        emit_pulse(v);
    }
}

void helicopter_emit_pulses(Helicopter *v)
{
    if (v->pulse_index < HELICOPTER_PULSE_POINTS &&
        ++v->ticks > GAME_TICKS_PER_SECOND * 0.3F) {
        emit_pulse(v);
    }
}

void helicopter_advance_route(Helicopter *v)
{
    if (move_helicopter(v)) {
        next_helicopter_point(v);
    }
}

void helicopter_brake_for_turn(Helicopter *v)
{
    v->enemy->speed -= v->movement->speed_step;
    if (v->enemy->speed <= 0) {
        v->enemy->speed = 0;
        v->action = HELICOPTER_FACE_PLAYER;
        v->enemy->target = &PLAYER(v)->position;
        v->ticks = 0;
    }
    advance_helicopter(v);
    v->enemy->rotation.x =
        step_angle(v->enemy->rotation.x, 0, v->movement->tilt_step);
    v->enemy->rotation.z =
        step_angle(v->enemy->rotation.z, 0, v->movement->tilt_step);
}

void helicopter_face_player(Helicopter *v)
{
    turn_helicopter(v);
    v->enemy->rotation.x =
        step_angle(v->enemy->rotation.x, 0, v->movement->tilt_step);
    v->enemy->rotation.z =
        step_angle(v->enemy->rotation.z, 0, v->movement->tilt_step);
    v->player_ahead = helicopter_player_ahead(v);
    if (can_aim_helicopter(v)) {
        v->action = HELICOPTER_APPROACH_PLAYER;
    } else if (++v->ticks > GAME_TICKS_PER_SECOND) {
        v->action = HELICOPTER_SELECT_STOP;
        v->enemy->flags &= ~HELICOPTER_AT_NEAREST_POINT;
    }
}

void helicopter_start_detail(Helicopter *v)
{
    v->count = v->timing->repeat_count;
    v->interval = v->timing->interval;
    v->detail_action = HELICOPTER_DETAIL_FIRE;
    v->detail = enemy_shared_motion_d;
    v->detail_frame = 0;
    v->enemy->flags &= ~(ENEMY_AIM_PENDING | ENEMY_AIM_STARTED);
    if (!v->extra_sound) {
        if (!v->variant) {
            v->extra_sound = play_enemy_sound(&v->task, &v->enemy->position,
                                              HELICOPTER_SFX_BURST);
        } else {
            v->extra_sound = play_enemy_sound(&v->task, &v->enemy->position,
                                              HEAVY_HELICOPTER_SFX_BURST);
        }
    }
}
