#include "timing.h"
#include "runtime.h"
#include "motion/angles.h"
#include "enemy/onishima/onishima.h"
#include "motion/mix.h"

#pragma opt_common_subs off
static inline void save_pose(Onishima *e)
{
    Motion **destination;

    copy_motion_frame(e->model, *(destination = &e->secondary), 0, e->motion,
                      0);
}

static inline void begin_fade(Onishima *e)
{
    e->blend = e->secondary;
    e->blend_frame = 0;
    e->weight = e->fade = 0.8F;
}

static inline void fade_previous(Onishima *e)
{
    e->fade -= 0.2F;
    if (e->fade < 0) {
        e->fade = 0;
    }
    e->weight = e->fade;
}

void onishima_motion_idle(Task *task)
{
    if (!ONISHIMA(task)->started) {
        save_pose(ONISHIMA(task));
        ONISHIMA(task)->base = onishima_motions[ONISHIMA_CLIP_IDLE];
        ONISHIMA(task)->frame = 0;
        begin_fade(ONISHIMA(task));
        ONISHIMA(task)->started++;
    } else {
        if (ONISHIMA(task)->fade <= 0) {
            ONISHIMA(task)->blend = 0;
            advance_motion(ONISHIMA(task)->base, &ONISHIMA(task)->frame, 1,
                           MOTION_LOOP);
        } else {
            fade_previous(ONISHIMA(task));
        }
        /* a step along x alone or z alone makes the product 0, and reads as
         * standing still */
        if ((ONISHIMA(task)->owner->position.x -
             ONISHIMA(task)->previous_position.x) *
                    (ONISHIMA(task)->owner->position.z -
                     ONISHIMA(task)->previous_position.z) !=
                0 ||
            ONISHIMA(task)->slide_yaw != ONISHIMA(task)->owner->rotation.y) {
            ONISHIMA(task)->animation = ONISHIMA_ANIM_RUN;
        }
    }
}

/* the stride weight moves toward owner->speed divided by this, at most 1.
 * a weight of 1 draws ONISHIMA_CLIP_FAST_STRIDE alone. at 30 ticks a
 * second this is onishima_movement.speed, KMH(30). under JGR_PAL50 it is
 * the next float above KMH(30) */
#define FAST_STRIDE_SPEED (2.777778F * MOTION_STEP)

void blend_onishima_stride(Task *task)
{
    float amount = ONISHIMA(task)->owner->speed;
    float delta;

    ONISHIMA(task)->base = onishima_motions[ONISHIMA_CLIP_STRIDE];
    ONISHIMA(task)->blend = onishima_motions[ONISHIMA_CLIP_FAST_STRIDE];
    ONISHIMA(task)->blend_frame = ONISHIMA(task)->frame =
        ONISHIMA(task)->stride;
    amount /= FAST_STRIDE_SPEED;
    if (amount > 1) {
        amount = 1;
    }
    delta = amount - ONISHIMA(task)->stride_weight;
    if (fabsf(delta) < 0.1F) {
        ONISHIMA(task)->stride_weight = amount;
    } else if (delta > 0) {
        ONISHIMA(task)->stride_weight += 0.1F;
    } else {
        ONISHIMA(task)->stride_weight -= 0.1F;
    }
    ONISHIMA(task)->weight = ONISHIMA(task)->stride_weight;
    advance_motion(onishima_motions[ONISHIMA_CLIP_STRIDE],
                   &ONISHIMA(task)->stride, 1, MOTION_LOOP);
}

void onishima_motion_run(Task *task)
{
    if (!ONISHIMA(task)->started) {
        save_pose(ONISHIMA(task));
        ONISHIMA(task)->base = onishima_motions[ONISHIMA_CLIP_STRIDE];
        advance_motion(ONISHIMA(task)->base, &ONISHIMA(task)->stride, 1,
                       MOTION_LOOP);
        ONISHIMA(task)->frame = ONISHIMA(task)->stride;
        begin_fade(ONISHIMA(task));
        ONISHIMA(task)->stride_weight = 0;
        ONISHIMA(task)->started++;
    } else if (ONISHIMA(task)->owner->speed == 0 &&
               ONISHIMA(task)->slide_yaw == ONISHIMA(task)->owner->rotation.y) {
        ONISHIMA(task)->animation = ONISHIMA_ANIM_IDLE;
    } else if (ONISHIMA(task)->fade > 0) {
        fade_previous(ONISHIMA(task));
        ONISHIMA(task)->stride_weight = 0;
    } else {
        blend_onishima_stride(task);
    }
}

void onishima_motion_slow(Task *task)
{
    if (!ONISHIMA(task)->started) {
        ONISHIMA(task)->base = onishima_motions[ONISHIMA_CLIP_SLOW];
        ONISHIMA(task)->started++;
    }
    if (ONISHIMA(task)->owner->position.x ==
            ONISHIMA(task)->previous_position.x &&
        ONISHIMA(task)->owner->position.z ==
            ONISHIMA(task)->previous_position.z) {
        ONISHIMA(task)->animation = ONISHIMA_ANIM_STOP;
    } else {
        advance_motion(ONISHIMA(task)->base, &ONISHIMA(task)->stride, 1,
                       MOTION_LOOP);
        ONISHIMA(task)->frame = ONISHIMA(task)->stride;
    }
}

void onishima_motion_stop(Task *task)
{
    if (!ONISHIMA(task)->started) {
        save_pose(ONISHIMA(task));
        ONISHIMA(task)->base = onishima_motions[ONISHIMA_CLIP_STOP];
        ONISHIMA(task)->frame = 0;
        begin_fade(ONISHIMA(task));
        ONISHIMA(task)->owner->speed = 0;
        ONISHIMA(task)->started++;
    } else if (ONISHIMA(task)->fade <= 0) {
        advance_motion(ONISHIMA(task)->base, &ONISHIMA(task)->frame, 1,
                       MOTION_LOOP);
    } else {
        fade_previous(ONISHIMA(task));
    }
}

void onishima_motion_noop(Task *task)
{
    (void)task;
}

/* the chance that the rest step plays ONISHIMA_CLIP_REST_OVERLAY each time
 * its idle clip ends */
#define REST_OVERLAY_CHANCE 0.1F

static inline void start_clip(Onishima *e, int clip)
{
    e->base = onishima_motions[clip];
    e->frame = 0;
    ++e->started;
}

static inline void play_clip_once(Onishima *e, int clip, int next_animation)
{
    if (!e->started) {
        start_clip(e, clip);
    } else if (advance_motion(e->base, &e->frame, 1, MOTION_CLAMP)) {
        e->animation = next_animation;
    }
}

void onishima_motion_rest(Task *task)
{
    if (!ONISHIMA(task)->started) {
        start_clip(ONISHIMA(task), ONISHIMA_CLIP_IDLE);
    } else if (advance_motion(ONISHIMA(task)->base, &ONISHIMA(task)->frame, 1,
                              MOTION_CLAMP)) {
        if (rand() / RAND_RANGE < REST_OVERLAY_CHANCE) {
            ONISHIMA(task)->animation = ONISHIMA_ANIM_REST_OVERLAY;
        } else {
            ONISHIMA(task)->frame = 0;
        }
    }
}

void onishima_motion_rest_overlay(Task *task)
{
    play_clip_once(ONISHIMA(task), ONISHIMA_CLIP_REST_OVERLAY,
                   ONISHIMA_ANIM_REST);
}

static inline void start_overlay(Onishima *e, int clip_a, int clip_b)
{
    e->overlay_frame = -1;
    ++e->started;
    if (e->overlay_variant) {
        e->overlay = onishima_motions[clip_a];
    } else {
        e->overlay = onishima_motions[clip_b];
    }
}

/* 1 degree. a standing fire step shows the stride clip when
 * move_onishima_to_target turned the heading down by at least this. the
 * difference is signed, so a turn up never shows it */
#define STRIDE_TURN 0xb6

static inline void step_stride(Task *task)
{
    ONISHIMA(task)->base = onishima_motions[ONISHIMA_CLIP_STRIDE];
    ONISHIMA(task)->blend = onishima_motions[ONISHIMA_CLIP_FAST_STRIDE];
    ONISHIMA(task)->frame = ONISHIMA(task)->blend_frame =
        ONISHIMA(task)->stride;
    blend_onishima_stride(task);
}

static inline void step_base(Task *task)
{
    if (ONISHIMA(task)->owner->speed != 0) {
        step_stride(task);
    } else {
        ONISHIMA(task)->base = onishima_motions[ONISHIMA_CLIP_IDLE];
        advance_motion(ONISHIMA(task)->base, &ONISHIMA(task)->frame, 1,
                       MOTION_LOOP);
    }
}

void onishima_motion_overlay_enter(Task *task)
{
    if (!ONISHIMA(task)->started) {
        start_overlay(ONISHIMA(task), ONISHIMA_CLIP_AIM_A, ONISHIMA_CLIP_AIM_B);
    }
    step_base(task);
    if (ONISHIMA(task)->overlay_variant) {
        advance_motion(onishima_motions[ONISHIMA_CLIP_AIM_A],
                       &ONISHIMA(task)->overlay_frame, 1, MOTION_CLAMP);
    } else {
        advance_motion(onishima_motions[ONISHIMA_CLIP_AIM_B],
                       &ONISHIMA(task)->overlay_frame, 1, MOTION_CLAMP);
    }
}

void onishima_motion_overlay_run(Task *task)
{
    if (!ONISHIMA(task)->started) {
        start_overlay(ONISHIMA(task), ONISHIMA_CLIP_FIRE_A,
                      ONISHIMA_CLIP_FIRE_B);
        ONISHIMA(task)->effect_motion = enemy_shared_motion_a;
        ONISHIMA(task)->effect_frame = -1;
    }
    if (ONISHIMA(task)->owner->speed != 0) {
        step_stride(task);
    } else {
        ONISHIMA(task)->blend = 0;
        if (signed_angle_difference(ONISHIMA(task)->owner->rotation.y,
                                    ONISHIMA(task)->yaw_before_turn) <
            STRIDE_TURN) {
            ONISHIMA(task)->base = onishima_motions[ONISHIMA_CLIP_IDLE];
        } else {
            ONISHIMA(task)->base = onishima_motions[ONISHIMA_CLIP_STRIDE];
        }
        advance_motion(ONISHIMA(task)->base, &ONISHIMA(task)->frame, 1,
                       MOTION_LOOP);
    }
    /* the frame follows ONISHIMA_CLIP_FIRE_A for either variant */
    advance_motion(onishima_motions[ONISHIMA_CLIP_FIRE_A],
                   &ONISHIMA(task)->overlay_frame, 1, MOTION_CLAMP);
    if (advance_motion(enemy_shared_motion_a, &ONISHIMA(task)->effect_frame, 1,
                       MOTION_CLAMP)) {
        ONISHIMA(task)->effect_motion = 0;
    }
}

void onishima_motion_overlay_exit(Task *task)
{
    if (!ONISHIMA(task)->started) {
        start_overlay(ONISHIMA(task), ONISHIMA_CLIP_LOWER_A,
                      ONISHIMA_CLIP_LOWER_B);
    }
    step_base(task);
    if (advance_motion(onishima_motions[ONISHIMA_CLIP_LOWER_A],
                       &ONISHIMA(task)->overlay_frame, 1, MOTION_CLAMP)) {
        ONISHIMA(task)->animation = ONISHIMA_ANIM_RUN;
    }
}

static inline void start_rest_pose(Onishima *e)
{
    e->frame = 0;
    ++e->started;
    e->base = onishima_motions[ONISHIMA_CLIP_ENTER_REST];
}

void onishima_motion_enter_rest(Task *task)
{
    if (!ONISHIMA(task)->started) {
        start_rest_pose(ONISHIMA(task));
    } else if (advance_motion(ONISHIMA(task)->base, &ONISHIMA(task)->frame, 1,
                              MOTION_CLAMP)) {
        ONISHIMA(task)->animation = ONISHIMA_ANIM_REST;
    }
}

void onishima_motion_slide_forward_light(Task *task)
{
    play_clip_once(ONISHIMA(task), ONISHIMA_CLIP_SLIDE_FORWARD_LIGHT,
                   ONISHIMA_ANIM_RECOVER_FORWARD);
}

void onishima_motion_slide_forward_hard(Task *task)
{
    play_clip_once(ONISHIMA(task), ONISHIMA_CLIP_SLIDE_FORWARD_HARD,
                   ONISHIMA_ANIM_RECOVER_FORWARD);
}

void onishima_motion_recover_forward(Task *task)
{
    play_clip_once(ONISHIMA(task), ONISHIMA_CLIP_RECOVER_FORWARD,
                   ONISHIMA_ANIM_IDLE);
}

void onishima_motion_slide_reverse_light(Task *task)
{
    play_clip_once(ONISHIMA(task), ONISHIMA_CLIP_SLIDE_REVERSE_LIGHT,
                   ONISHIMA_ANIM_RECOVER_REVERSE);
}

void onishima_motion_slide_reverse_hard(Task *task)
{
    play_clip_once(ONISHIMA(task), ONISHIMA_CLIP_SLIDE_REVERSE_HARD,
                   ONISHIMA_ANIM_RECOVER_REVERSE);
}

void onishima_motion_recover_reverse(Task *task)
{
    play_clip_once(ONISHIMA(task), ONISHIMA_CLIP_RECOVER_REVERSE,
                   ONISHIMA_ANIM_IDLE);
}

void onishima_motion_hold(Task *task)
{
    if (!ONISHIMA(task)->started) {
        start_rest_pose(ONISHIMA(task));
    } else {
        advance_motion(ONISHIMA(task)->base, &ONISHIMA(task)->frame, 1,
                       MOTION_LOOP);
    }
}
