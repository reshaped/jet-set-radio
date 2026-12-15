#include "enemy/tank/tank.h"
#include "enemy/enemy_sound_slots.h"

void tank_motion_idle(Tank *tank)
{
    if (!tank->started) {
        tank->motion = tank_motions[TANK_CLIP_IDLE];
        tank->frame = 0;
        tank->layer = 0;
        ++tank->started;
    } else {
        advance_motion(tank->motion, &tank->frame, 1, MOTION_LOOP);
        if (tank->point.speed &&
            (tank->point.velocity.x || tank->point.velocity.z)) {
            tank->animation = TANK_ANIM_START;
        }
    }
}

void tank_motion_start(Tank *tank)
{
    offer_enemy_sound(&tank->point.position, ENEMY_SOUND_18_FLIGHT);
    if (!tank->started) {
        tank->motion = tank_motions[TANK_CLIP_START];
        tank->frame = 0;
        tank->layer = tank_motions[TANK_CLIP_LAYER];
        tank->layer_frame = tank->parity;
        ++tank->started;
    } else {
        if (advance_motion(tank->motion, &tank->frame, 1, MOTION_CLAMP)) {
            tank->animation = TANK_ANIM_MOVING;
        }
        tank->layer_frame = tank->parity;
    }
}

void tank_motion_moving(Tank *tank)
{
    offer_enemy_sound(&tank->point.position, ENEMY_SOUND_18_FLIGHT);
    if (!tank->started) {
        tank->motion = tank_motions[TANK_CLIP_MOVE];
        tank->frame = 0;
        tank->layer = tank_motions[TANK_CLIP_LAYER];
        ++tank->started;
    } else {
        advance_motion(tank->motion, &tank->frame, 1, MOTION_LOOP);
        tank->layer_frame = tank->parity;
        if (!tank->point.speed ||
            (!tank->point.velocity.x && !tank->point.velocity.z)) {
            tank->animation = TANK_ANIM_IDLE;
        }
    }
}

void tank_motion_brake(Tank *tank)
{
    offer_enemy_sound(&tank->point.position, ENEMY_SOUND_18_FLIGHT);
    if (!tank->started) {
        tank->motion = tank_motions[TANK_CLIP_BRAKE];
        tank->frame = 0;
        tank->layer = tank_motions[TANK_CLIP_LAYER];
        ++tank->started;
    } else {
        if (advance_motion(tank->motion, &tank->frame, 1, MOTION_CLAMP)) {
            tank->animation = TANK_ANIM_IDLE;
        }
        tank->layer_frame = tank->parity;
    }
}

void tank_motion_turn_start(Tank *tank)
{
    offer_enemy_sound(&tank->point.position, ENEMY_SOUND_18_FLIGHT);
    if (!tank->started) {
        if (tank->turn_negative) {
            tank->motion = tank_motions[TANK_CLIP_TURN_A_ENTER];
        } else {
            tank->motion = tank_motions[TANK_CLIP_TURN_B_ENTER];
        }
        tank->frame = 0;
        tank->layer = tank_motions[TANK_CLIP_LAYER];
        ++tank->started;
    } else {
        if (advance_motion(tank->motion, &tank->frame, 1, MOTION_CLAMP)) {
            tank->animation = TANK_ANIM_TURN_LOOP;
        }
        tank->layer_frame = tank->parity;
    }
}

void tank_motion_turn_loop(Tank *tank)
{
    offer_enemy_sound(&tank->point.position, ENEMY_SOUND_18_FLIGHT);
    if (!tank->started) {
        if (tank->turn_negative) {
            tank->motion = tank_motions[TANK_CLIP_TURN_A_LOOP];
        } else {
            tank->motion = tank_motions[TANK_CLIP_TURN_B_LOOP];
        }
        tank->frame = 0;
        tank->layer = tank_motions[TANK_CLIP_LAYER];
        ++tank->started;
    } else {
        advance_motion(tank->motion, &tank->frame, 1, MOTION_LOOP);
        tank->layer_frame = tank->parity;
    }
}

void tank_motion_turn_end(Tank *tank)
{
    offer_enemy_sound(&tank->point.position, ENEMY_SOUND_18_FLIGHT);
    if (!tank->started) {
        if (tank->turn_negative) {
            tank->motion = tank_motions[TANK_CLIP_TURN_A_EXIT];
        } else {
            tank->motion = tank_motions[TANK_CLIP_TURN_B_EXIT];
        }
        tank->frame = 0;
        tank->layer = tank_motions[TANK_CLIP_LAYER];
        ++tank->started;
    } else {
        if (advance_motion(tank->motion, &tank->frame, 1, MOTION_CLAMP)) {
            tank->animation = TANK_ANIM_IDLE;
        }
        tank->layer_frame = tank->parity;
    }
}

void tank_motion_fire(Tank *tank)
{
    if (!tank->started) {
        tank->motion = tank_motions[TANK_CLIP_FIRE];
        tank->frame = 0;
        tank->first = tank_first_motion;
        tank->second = tank_second_motion;
        tank->first_frame = 0;
        tank->second_frame = 0;
        tank->fade = 0;
        ++tank->started;
    } else {
        if (advance_motion(tank->motion, &tank->frame, 1, MOTION_CLAMP)) {
            tank->animation = TANK_ANIM_IDLE;
        }
    }
}

void tank_motion_overlay_enter(Tank *tank)
{
    if (!tank->overlay_started) {
        tank->overlay_motion = tank_motions[TANK_CLIP_OVERLAY_ENTER];
        tank->overlay_frame = 0;
        ++tank->overlay_started;
    } else {
        if (advance_motion(tank->overlay_motion, &tank->overlay_frame, 1,
                           MOTION_CLAMP)) {
            tank->overlay = TANK_ANIM_OVERLAY_LOOP;
            tank->overlay_started = 0;
        }
    }
}

void tank_motion_overlay_loop(Tank *tank)
{
    if (!tank->overlay_started) {
        tank->overlay_motion = tank_motions[TANK_CLIP_OVERLAY_LOOP];
        tank->overlay_frame = 0;
        ++tank->overlay_started;
    } else {
        advance_motion(tank->overlay_motion, &tank->overlay_frame, 1,
                       MOTION_LOOP);
    }
}

#pragma opt_common_subs off
void tank_motion_overlay_exit(Tank *tank)
{
    if (!tank->overlay_started) {
        tank->overlay_motion = tank_motions[TANK_CLIP_OVERLAY_EXIT];
        tank->overlay_frame = 0;
        ++tank->overlay_started;
    } else {
        if (advance_motion(tank->overlay_motion, &tank->overlay_frame, 1,
                           MOTION_CLAMP)) {
            tank->overlay = TANK_ANIM_NO_OVERLAY;
            tank->overlay_started = 0;
            tank->overlay_motion = 0;
        }
    }
}
