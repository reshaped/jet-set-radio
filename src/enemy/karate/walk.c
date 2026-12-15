#include "timing.h"
#include "runtime.h"
#include "system/member_offset.h"
#include "enemy/karate/karate.h"
#include "enemy/enemy_sound.h"
#include "motion/mix.h"

#ifdef __MWERKS__
#pragma push
#pragma opt_common_subs off
#pragma inline_depth(8)
#endif

#include "enemy/squad/member_action_sound.h"
#include "enemy/squad/member_transition.h"

/* the stride weight moves toward the member's speed divided by this, at
 * most 1. a weight of 1 draws MEMBER_CLIP_FAST_STRIDE alone. at 30 ticks a
 * second this is guard_movement.max_speed, KMH(15). under JGR_PAL50 it is
 * the next float above KMH(15) */
#define FAST_STRIDE_SPEED (1.38888896F * MOTION_STEP)

void guard_motion_walk(Task *task)
{
    EnemyMember *m = MEMBER(task);
    float speed, delta, timer;
    if (!m->started) {
        save_member_pose(m);
        m->base = m->motions[MEMBER_CLIP_STRIDE];
        advance_motion(m->base, &m->stride_frame, 1.0F, MOTION_LOOP);
        m->frame = m->stride_frame;
        begin_member_transition(m);
        m->stride_weight = 0.0F;
        ++m->started;
        return;
    }
    speed = m->point.speed;
    if (speed == 0.0F && m->saved_yaw == m->point.rotation.y) {
        m->animation = MEMBER_ANIM_IDLE;
        return;
    }
    if (m->fade_weight > 0.0F) {
        fade_member_transition(m);
        m->stride_weight = 0.0F;
        advance_motion(m->base, &m->stride_frame, 0.7F, MOTION_LOOP);
        return;
    }
    m->base = m->motions[MEMBER_CLIP_STRIDE];
    m->blend = m->motions[MEMBER_CLIP_FAST_STRIDE];
    m->blend_frame = m->frame = m->stride_frame;
    speed /= FAST_STRIDE_SPEED;
    if (speed > 1.0F) {
        speed = 1.0F;
    }
    delta = speed - m->stride_weight;
    if (fabs(delta) < 0.1F) {
        m->stride_weight = speed;
    } else if (delta > 0.0F) {
        m->stride_weight += 0.1F;
    } else {
        m->stride_weight -= 0.1F;
    }
    m->weight = m->stride_weight;
    advance_motion(m->base, &m->stride_frame, m->weight * 0.3F + 0.7F,
                   MOTION_LOOP);
    timer = m->stride_frame;
    if ((timer >= 4 && timer < 5) || (timer >= 16 && timer < 17)) {
        /* update_enemy_member clears sound_b once its sound finishes */
        if (!m->sound_b) {
            SoundEffect *sound;
            PLAY_MEMBER_SOUND(task, ENEMY_CUE_MOVE, sound);
            m->sound_b = sound;
        }
    }
}

#ifdef __MWERKS__
#pragma pop
#endif
