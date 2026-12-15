#pragma opt_common_subs off
#include "timing.h"
#include "enemy/enemy_resources.h"
#include "motion/angles.h"
#include "enemy/beam/beam.h"

/* 15 km/h as units a tick, at either tick rate */
#define RETREAT_BLEND_SPEED (1.38888896F * MOTION_STEP)

static inline void set_turn_overlay(Task *task, int aim_offset)
{
    if (aim_offset < 0) {
        BEAM(task)->overlay_motion =
            sniper_motions[SNIPER_CLIP_ALT_TURN_NEGATIVE];
        if (aim_offset <= -0x2000) {
            BEAM(task)->overlay_frame = 1.0F;
        } else {
            BEAM(task)->overlay_frame = aim_offset / -8192.0F;
        }
    } else {
        BEAM(task)->overlay_motion =
            sniper_motions[SNIPER_CLIP_ALT_TURN_POSITIVE];
        if (aim_offset >= 0x2000) {
            BEAM(task)->overlay_frame = 1.0F;
        } else {
            BEAM(task)->overlay_frame = aim_offset / 8192.0F;
        }
    }
}

void beam_motion_turn(Task *task)
{
    if (!BEAM(task)->started) {
        if (!BEAM(task)->variant) {
            BEAM(task)->motion = sniper_motions[SNIPER_CLIP_IDLE];
        } else {
            BEAM(task)->motion = sniper_motions[SNIPER_CLIP_ALT_IDLE];
        }
        BEAM(task)->frame = 0.0F;
        ++BEAM(task)->started;
        return;
    }
    if (BEAM(task)->previous_yaw != BEAM(task)->rotation.y) {
        int to_previous = signed_angle_difference(BEAM(task)->rotation.y,
                                                  BEAM(task)->previous_yaw);
        if (!BEAM(task)->variant) {
            if (to_previous < 0) {
                BEAM(task)->motion = sniper_motions[SNIPER_CLIP_TURN_POSITIVE];
            } else {
                BEAM(task)->motion = sniper_motions[SNIPER_CLIP_TURN_NEGATIVE];
            }
        } else {
            set_turn_overlay(task, to_previous);
        }
    } else if (!BEAM(task)->variant) {
        BEAM(task)->motion = sniper_motions[SNIPER_CLIP_IDLE];
    } else {
        BEAM(task)->overlay_motion = 0;
    }
    advance_motion(BEAM(task)->motion, &BEAM(task)->frame, 1.0F, MOTION_LOOP);
}

void beam_motion_fire(Task *task)
{
    if (!BEAM(task)->started) {
        if (!BEAM(task)->variant) {
            BEAM(task)->motion = sniper_motions[SNIPER_CLIP_FIRE];
        } else {
            BEAM(task)->motion = sniper_motions[SNIPER_CLIP_ALT_FIRE];
            if (BEAM(task)->previous_yaw != BEAM(task)->rotation.y) {
                int to_previous = signed_angle_difference(
                    BEAM(task)->rotation.y, BEAM(task)->previous_yaw);
                set_turn_overlay(task, to_previous);
            }
        }
        BEAM(task)->frame = 0.0F;
        BEAM(task)->part_motion = enemy_shared_motion_c;
        BEAM(task)->part_frame = 0.0F;
        ++BEAM(task)->started;
        return;
    }
    if (advance_motion(BEAM(task)->motion, &BEAM(task)->frame, 1.0F,
                       MOTION_CLAMP)) {
        BEAM(task)->animation = SNIPER_ANIM_TURN;
    }
    if (BEAM(task)->part_motion &&
        advance_motion(BEAM(task)->part_motion, &BEAM(task)->part_frame, 1.0F,
                       MOTION_CLAMP)) {
        BEAM(task)->part_motion = 0;
    }
}

void beam_motion_begin_retreat(Task *task)
{
    if (!BEAM(task)->started) {
        if (!BEAM(task)->variant) {
            BEAM(task)->motion = sniper_motions[SNIPER_CLIP_BEGIN_RETREAT];
        } else {
            BEAM(task)->motion = sniper_motions[SNIPER_CLIP_ALT_BEGIN_RETREAT];
        }
        BEAM(task)->frame = 0.0F;
        ++BEAM(task)->started;
        return;
    }
    if (advance_motion(BEAM(task)->motion, &BEAM(task)->frame, 1.0F,
                       MOTION_CLAMP)) {
        BEAM(task)->animation = SNIPER_ANIM_RETREAT;
    }
}

void beam_motion_retreat(Task *task)
{
    if (!BEAM(task)->started) {
        BEAM(task)->motion = sniper_motions[SNIPER_CLIP_RETREAT];
        BEAM(task)->frame = -1.0F;
        ++BEAM(task)->started;
    }
    if (BEAM(task)->owner->speed < RETREAT_BLEND_SPEED) {
        float rate;
        BEAM(task)->blend_motion = sniper_motions[SNIPER_CLIP_RETREAT_SLOW];
        BEAM(task)->blend =
            1.0F - BEAM(task)->owner->speed / RETREAT_BLEND_SPEED;
        rate = BEAM(task)->blend + 0.2F;
        if (rate > 1.0F) {
            rate = 1.0F;
        }
        advance_motion(BEAM(task)->motion, &BEAM(task)->frame, rate,
                       MOTION_LOOP);
        BEAM(task)->blend_frame = BEAM(task)->frame;
    } else {
        BEAM(task)->blend_motion = 0;
        advance_motion(BEAM(task)->motion, &BEAM(task)->frame, 1.0F,
                       MOTION_LOOP);
    }
}
