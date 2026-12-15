#pragma opt_common_subs off
#include "runtime.h"
#include "enemy/turban/turban.h"

/* the chance that the rest step plays its overlay when the rest clip ends */
#define REST_OVERLAY_CHANCE 0.1F

static inline void start_clip(Turban *enemy, int index)
{
    enemy->motion = turban_motions[index];
    enemy->frame = 0.0F;
    ++enemy->started;
}

void turban_motion_wake(Task *task)
{
    if (!TURBAN(task)->started) {
        start_clip(TURBAN(task), TURBAN_CLIP_WAKE);
    } else if (advance_motion(TURBAN(task)->motion, &TURBAN(task)->frame, 1.0F,
                              MOTION_CLAMP)) {
        TURBAN(task)->animation = TURBAN_ANIM_IDLE;
    }
}

void turban_motion_rest(Task *task)
{
    if (!TURBAN(task)->started) {
        start_clip(TURBAN(task), TURBAN_CLIP_IDLE);
    } else if (advance_motion(TURBAN(task)->motion, &TURBAN(task)->frame, 1.0F,
                              MOTION_CLAMP)) {
        if (rand() / RAND_RANGE < REST_OVERLAY_CHANCE) {
            TURBAN(task)->animation = TURBAN_ANIM_REST_OVERLAY;
        } else {
            TURBAN(task)->frame = 0.0F;
        }
    }
}

void turban_motion_rest_overlay(Task *task)
{
    if (!TURBAN(task)->started) {
        TURBAN(task)->motion = turban_motions[TURBAN_CLIP_IDLE];
        TURBAN(task)->overlay = turban_motions[TURBAN_CLIP_REST_OVERLAY];
        TURBAN(task)->frame = 0.0F;
        TURBAN(task)->overlay_frame = 0.0F;
        ++TURBAN(task)->started;
    } else if (advance_motion(TURBAN(task)->overlay,
                              &TURBAN(task)->overlay_frame, 1.0F,
                              MOTION_CLAMP)) {
        TURBAN(task)->animation = TURBAN_ANIM_REST;
    }
}

void turban_motion_trail_start(Task *task)
{
    if (!TURBAN(task)->started) {
        start_clip(TURBAN(task), TURBAN_CLIP_TRAIL_START);
    } else if (advance_motion(TURBAN(task)->motion, &TURBAN(task)->frame, 1.0F,
                              MOTION_CLAMP)) {
        TURBAN(task)->animation = TURBAN_ANIM_TRAIL_LOOP;
    }
}

void turban_motion_trail_loop(Task *task)
{
    if (!TURBAN(task)->started) {
        start_clip(TURBAN(task), TURBAN_CLIP_TRAIL_LOOP);
    } else {
        advance_motion(TURBAN(task)->motion, &TURBAN(task)->frame, 1.0F,
                       MOTION_LOOP);
    }
}

void turban_motion_trail_end(Task *task)
{
    if (!TURBAN(task)->started) {
        start_clip(TURBAN(task), TURBAN_CLIP_TRAIL_END);
    } else if (advance_motion(TURBAN(task)->motion, &TURBAN(task)->frame, 1.0F,
                              MOTION_CLAMP)) {
        TURBAN(task)->animation = TURBAN_ANIM_IDLE;
    }
}

void turban_motion_jump(Task *task)
{
    if (!TURBAN(task)->started) {
        start_clip(TURBAN(task), TURBAN_CLIP_JUMP);
    } else {
        advance_motion(TURBAN(task)->motion, &TURBAN(task)->frame, 1.0F,
                       MOTION_CLAMP);
    }
}

void turban_motion_land(Task *task)
{
    if (!TURBAN(task)->started) {
        start_clip(TURBAN(task), TURBAN_CLIP_LAND);
    } else if (advance_motion(TURBAN(task)->motion, &TURBAN(task)->frame, 1.0F,
                              MOTION_CLAMP)) {
        TURBAN(task)->animation = TURBAN_ANIM_RUN;
    }
}
