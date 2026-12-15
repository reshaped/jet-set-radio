#pragma opt_common_subs off
#include "timing.h"
#include "runtime.h"
#include "enemy/rivals/scene_trio.h"

float floorf(float x);

/* the speed, 15 km/h, at or above which the run clip plays at its own rate.
 * a slower trio plays it faster, up to MAX_RUN_RATE times */
#define RUN_CLIP_SPEED (1.388889F * MOTION_STEP)
#define MAX_RUN_RATE 1.7F

void scene_trio_motion_idle(Task *task)
{
    if (!TRIO(task)->started) {
        TRIO(task)->motion = TRIO(task)->motions[TRIO_ANIM_IDLE];
        TRIO(task)->frame =
            floorf(TRIO(task)->motion->frames * (rand() / RAND_RANGE));
        ++TRIO(task)->started;
    } else {
        advance_motion(TRIO(task)->motion, &TRIO(task)->frame, 1, MOTION_LOOP);
        advance_motion(TRIO(task)->spray_motion, &TRIO(task)->spray_frame, 1,
                       MOTION_LOOP);
    }
}

void scene_trio_motion_move(Task *task)
{
    if (!TRIO(task)->started) {
        TRIO(task)->motion = TRIO(task)->motions[TRIO_ANIM_MOVE];
        ++TRIO(task)->started;
    }
    if (TRIO(task)->enemy->speed < RUN_CLIP_SPEED) {
        float rate = 2 - TRIO(task)->enemy->speed / RUN_CLIP_SPEED;
        if (rate > MAX_RUN_RATE) {
            rate = MAX_RUN_RATE;
        }
        advance_motion(TRIO(task)->motion, &TRIO(task)->stride, rate,
                       MOTION_LOOP);
    } else {
        advance_motion(TRIO(task)->motion, &TRIO(task)->stride, 1, MOTION_LOOP);
    }
    TRIO(task)->frame = TRIO(task)->stride;
}

void scene_trio_motion_react(Task *task)
{
    if (!TRIO(task)->started) {
        TRIO(task)->motion = TRIO(task)->motions[TRIO_ANIM_REACT];
        TRIO(task)->frame = 0;
        ++TRIO(task)->started;
        if (!TRIO(task)->sound) {
            TRIO(task)->sound = play_enemy_sound(
                task, &TRIO(task)->enemy->position, TRIO(task)->sound_code);
        }
        return;
    }
    if (advance_motion(TRIO(task)->motion, &TRIO(task)->frame, 1,
                       MOTION_CLAMP)) {
        TRIO(task)->animation = TRIO_ANIM_MOVE;
    }
}
