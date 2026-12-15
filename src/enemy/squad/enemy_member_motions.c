#include "timing.h"
#include "runtime.h"
#include "enemy/squad/enemy_member.h"
#include "motion/mix.h"

/* the stride blends fully into MEMBER_CLIP_FAST_STRIDE at this speed */
#define FAST_STRIDE_SPEED (1.388889F * MOTION_STEP)

#pragma opt_common_subs off

/* frame 0 of the member's motion holds last tick's pose. a new clip fades in
 * from this copy of it */
static inline void save_pose(EnemyMember *member)
{
    Motion **destination;

    copy_motion_frame(member->model, *(destination = &member->secondary), 0,
                      member->motion, 0);
}

static inline void advance_overlay(EnemyMember *m)
{
    Motion *overlay;

    if ((m->point.flags & MEMBER_CLOSE_TO_PLAYER) &&
        (overlay = m->motions[MEMBER_CLIP_CLOSE_OVERLAY]) != UNUSED_MOTION) {
        m->overlay = overlay;
        advance_motion(m->overlay, &m->overlay_frame, 1, MOTION_LOOP);
    } else {
        m->overlay = 0;
    }
}

static inline void begin_fade(EnemyMember *m)
{
    m->blend = m->secondary;
    m->blend_frame = 0;
    m->weight = m->fade_weight = 0.8F;
}

static inline void fade_previous(EnemyMember *m)
{
    m->fade_weight -= 0.2F;
    if (m->fade_weight < 0) {
        m->fade_weight = 0;
    }
    m->weight = m->fade_weight;
}

void member_motion_idle(Task *task)
{
    Motion *motion;
    Motion **motions;

    advance_overlay(MEMBER(task));
    if (!MEMBER(task)->started) {
        save_pose(MEMBER(task));
        motions = MEMBER(task)->motions;
        if ((motion = motions[MEMBER_CLIP_IDLE]) == UNUSED_MOTION) {
            MEMBER(task)->base = motions[MEMBER_CLIP_WAIT];
        } else {
            MEMBER(task)->base = motion;
        }
        MEMBER(task)->frame = 0;
        begin_fade(MEMBER(task));
        MEMBER(task)->started++;
    } else {
        if (MEMBER(task)->fade_weight <= 0) {
            MEMBER(task)->blend = 0;
            advance_motion(MEMBER(task)->base, &MEMBER(task)->frame, 1,
                           MOTION_LOOP);
        } else {
            fade_previous(MEMBER(task));
        }
        /* movement along one axis alone keeps the idle pose */
        if ((MEMBER(task)->point.position.x - MEMBER(task)->previous.x) *
                (MEMBER(task)->point.position.z - MEMBER(task)->previous.z) !=
            0) {
            MEMBER(task)->animation = MEMBER_ANIM_STRIDE;
        }
    }
}

static inline void blend_stride(EnemyMember *m, float speed)
{
    float delta;

    m->base = m->motions[MEMBER_CLIP_STRIDE];
    m->blend = m->motions[MEMBER_CLIP_FAST_STRIDE];
    m->blend_frame = m->frame = m->stride_frame;
    speed /= FAST_STRIDE_SPEED;
    if (speed > 1) {
        speed = 1;
    }
    delta = speed - m->stride_weight;
    if (fabsf(delta) < 0.1F) {
        m->stride_weight = speed;
    } else if (delta > 0) {
        m->stride_weight += 0.1F;
    } else {
        m->stride_weight -= 0.1F;
    }
    m->weight = m->stride_weight;
}

void member_motion_stride(Task *task)
{
    float speed;

    advance_overlay(MEMBER(task));
    if (!MEMBER(task)->started) {
        save_pose(MEMBER(task));
        MEMBER(task)->base = MEMBER(task)->motions[MEMBER_CLIP_STRIDE];
        advance_motion(MEMBER(task)->base, &MEMBER(task)->stride_frame, 1,
                       MOTION_LOOP);
        MEMBER(task)->frame = MEMBER(task)->stride_frame;
        begin_fade(MEMBER(task));
        MEMBER(task)->stride_weight = 0;
        MEMBER(task)->started++;
    } else {
        speed = MEMBER(task)->point.speed;
        if (speed == 0) {
            MEMBER(task)->animation = MEMBER_ANIM_IDLE;
        } else if (MEMBER(task)->fade_weight > 0) {
            fade_previous(MEMBER(task));
            MEMBER(task)->stride_weight = 0;
            advance_motion(MEMBER(task)->base, &MEMBER(task)->stride_frame,
                           0.7F, MOTION_LOOP);
        } else {
            blend_stride(MEMBER(task), speed);
            advance_motion(MEMBER(task)->base, &MEMBER(task)->stride_frame,
                           MEMBER(task)->weight * 0.3F + 0.7F, MOTION_LOOP);
        }
    }
}

void member_motion_slow(Task *task)
{
    if (!MEMBER(task)->started) {
        MEMBER(task)->base = MEMBER(task)->motions[MEMBER_CLIP_SLOW];
        MEMBER(task)->started++;
    }
    if (MEMBER(task)->point.position.x == MEMBER(task)->previous.x &&
        MEMBER(task)->point.position.z == MEMBER(task)->previous.z) {
        MEMBER(task)->animation = MEMBER_ANIM_STOP;
    } else {
        advance_motion(MEMBER(task)->base, &MEMBER(task)->stride_frame, 1,
                       MOTION_LOOP);
        MEMBER(task)->frame = MEMBER(task)->stride_frame;
    }
}

void member_motion_stop(Task *task)
{
    if (!MEMBER(task)->started) {
        save_pose(MEMBER(task));
        MEMBER(task)->base = MEMBER(task)->motions[MEMBER_CLIP_STOP];
        MEMBER(task)->frame = 0;
        begin_fade(MEMBER(task));
        MEMBER(task)->point.speed = 0;
        MEMBER(task)->started++;
    } else if (MEMBER(task)->fade_weight <= 0) {
        advance_motion(MEMBER(task)->base, &MEMBER(task)->frame, 1,
                       MOTION_LOOP);
    } else {
        fade_previous(MEMBER(task));
    }
}

void member_motion_jump(Task *task)
{
#ifdef NONMATCHING
    if (!MEMBER(task)->started) {
        MEMBER(task)->base = MEMBER(task)->motions[MEMBER_CLIP_JUMP];
        MEMBER(task)->frame = 0;
        MEMBER(task)->started++;
    } else {
        Motion *motion = MEMBER(task)->base;
        float interval = MEMBER(task)->group->movement->interval;
        if (motion && interval > 0.0F) {
            float speed = (float)motion->frames / interval;
            advance_motion(motion, &MEMBER(task)->frame, speed, MOTION_CLAMP);
        }
    }
#else
    Motion *motion = MEMBER(task)->base;
    float speed =
        (float)motion->frames / MEMBER(task)->group->movement->interval;
    if (!MEMBER(task)->started) {
        MEMBER(task)->base = MEMBER(task)->motions[MEMBER_CLIP_JUMP];
        MEMBER(task)->frame = 0;
        MEMBER(task)->started++;
    } else {
        advance_motion(motion, &MEMBER(task)->frame, speed, MOTION_CLAMP);
    }
#endif
}

static inline void play_clip_once(EnemyMember *m, int clip, float frame,
                                  int next_animation)
{
    if (!m->started) {
        m->base = m->motions[clip];
        m->frame = frame;
        m->started++;
    } else if (advance_motion(m->base, &m->frame, 1, MOTION_CLAMP)) {
        m->animation = next_animation;
    }
}

static inline void play_motion(EnemyMember *m, int clip, int clamp)
{
    if (!m->started) {
        m->base = m->motions[clip];
        m->frame = 0;
        m->started++;
    } else {
        advance_motion(m->base, &m->frame, 1, clamp);
    }
}

void member_motion_start_grab(Task *task)
{
    play_clip_once(MEMBER(task), MEMBER_CLIP_START_GRAB, 0,
                   MEMBER_ANIM_HOLD_GRAB);
}
void member_motion_hold_grab(Task *task)
{
    play_motion(MEMBER(task), MEMBER_CLIP_HOLD_GRAB, MOTION_LOOP);
}
void member_motion_release_grab(Task *task)
{
    play_motion(MEMBER(task), MEMBER_CLIP_RELEASE_GRAB, MOTION_CLAMP);
}

void member_motion_wait(Task *task)
{
    if (!MEMBER(task)->started) {
        MEMBER(task)->base = MEMBER(task)->motions[MEMBER_CLIP_WAIT];
        MEMBER(task)->overlay_frame = MEMBER(task)->frame = 0;
        MEMBER(task)->started++;
    } else {
        advance_motion(MEMBER(task)->base, &MEMBER(task)->frame, 1,
                       MOTION_LOOP);
        if (!MEMBER(task)->overlay) {
            if (rand() / RAND_RANGE < 0.01F) {
                MEMBER(task)->overlay =
                    MEMBER(task)->motions[MEMBER_CLIP_WAIT_OVERLAY];
            }
        } else if (advance_motion(MEMBER(task)->overlay,
                                  &MEMBER(task)->overlay_frame, 1,
                                  MOTION_CLAMP)) {
            MEMBER(task)->overlay = 0;
            MEMBER(task)->overlay_frame = 0;
        }
    }
}

void member_motion_wake(Task *task)
{
    play_motion(MEMBER(task), MEMBER_CLIP_WAKE, MOTION_CLAMP);
}
void member_motion_slide_forward_a(Task *task)
{
    play_clip_once(MEMBER(task), MEMBER_CLIP_SLIDE_FORWARD_A, 0,
                   MEMBER_ANIM_RECOVER_FORWARD);
}
void member_motion_slide_forward_b(Task *task)
{
    play_clip_once(MEMBER(task), MEMBER_CLIP_SLIDE_FORWARD_B, 0,
                   MEMBER_ANIM_RECOVER_FORWARD);
}
void member_motion_recover_forward(Task *task)
{
    play_clip_once(MEMBER(task), MEMBER_CLIP_RECOVER_FORWARD, 0,
                   MEMBER_ANIM_IDLE);
}
void member_motion_slide_reverse_a(Task *task)
{
    play_clip_once(MEMBER(task), MEMBER_CLIP_SLIDE_REVERSE_A, 0,
                   MEMBER_ANIM_RECOVER_REVERSE);
}
void member_motion_slide_reverse_b(Task *task)
{
    play_clip_once(MEMBER(task), MEMBER_CLIP_SLIDE_REVERSE_B, 0,
                   MEMBER_ANIM_RECOVER_REVERSE);
}
void member_motion_recover_reverse(Task *task)
{
    play_clip_once(MEMBER(task), MEMBER_CLIP_RECOVER_REVERSE, 0,
                   MEMBER_ANIM_IDLE);
}

static inline void select_action_motion(EnemyMember *m)
{
    Motion *action;

    if (!m->grab_slot &&
        (action = m->motions[MEMBER_CLIP_FIRST_SLOT_ACTION]) != UNUSED_MOTION) {
        m->base = action;
    } else {
        m->base = m->motions[MEMBER_CLIP_ACTION];
    }
    m->frame = 0;
}

void member_motion_enter_action(Task *task)
{
    if (!MEMBER(task)->started) {
        select_action_motion(MEMBER(task));
        save_pose(MEMBER(task));
        MEMBER(task)->blend = MEMBER(task)->secondary;
        MEMBER(task)->blend_frame = 0;
        MEMBER(task)->weight = 0.8F;
        MEMBER(task)->started++;
    } else {
        MEMBER(task)->weight -= 0.2F;
        if (MEMBER(task)->weight <= 0) {
#ifdef NONMATCHING
            MEMBER(task)->weight = 0.0F;
#endif
            MEMBER(task)->animation = MEMBER_ANIM_LOOP_SELECTED_ACTION;
        }
    }
}

void member_motion_loop_selected_action(Task *task)
{
    if (!MEMBER(task)->started) {
        select_action_motion(MEMBER(task));
        MEMBER(task)->started++;
    } else {
        advance_motion(MEMBER(task)->base, &MEMBER(task)->frame, 1,
                       MOTION_LOOP);
    }
}

void member_motion_hit_forward(Task *task)
{
    play_clip_once(MEMBER(task), MEMBER_CLIP_SLIDE_FORWARD_B, 11,
                   MEMBER_ANIM_RECOVER_FORWARD);
}
void member_motion_hit_reverse(Task *task)
{
    play_clip_once(MEMBER(task), MEMBER_CLIP_SLIDE_REVERSE_A, 0,
                   MEMBER_ANIM_RECOVER_REVERSE);
}

void advance_member_stride(Task *task)
{
    float speed = MEMBER(task)->point.speed;
    blend_stride(MEMBER(task), speed);
    advance_motion(MEMBER(task)->motions[MEMBER_CLIP_STRIDE],
                   &MEMBER(task)->stride_frame, 1, MOTION_LOOP);
}
