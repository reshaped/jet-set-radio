#include "enemy/squad/enemy_squads.h"
#include "enemy/enemy_resources.h"
#include "enemy/enemy_tracking.h"
#include "motion/angles.h"
#include "enemy/squad/member_effect.h"
#include "enemy/enemy_sound.h"

/* the riot police's attack clips in motions[]. a member standing still plays
 * the plain clip as its base. a moving member strides, and plays the
 * matching _OVERLAY clip over the stride. turning in place, an active member
 * adds RIOT_CLIP_TURN_NEGATIVE or RIOT_CLIP_TURN_POSITIVE by its turn's
 * sign */
#define RIOT_CLIP_ENTER 26
#define RIOT_CLIP_ENTER_OVERLAY 27
#define RIOT_CLIP_ACTIVE 28
#define RIOT_CLIP_ACTIVE_OVERLAY 29
#define RIOT_CLIP_RECOVER 30
#define RIOT_CLIP_RECOVER_OVERLAY 31
#define RIOT_CLIP_TURN_NEGATIVE 34
#define RIOT_CLIP_TURN_POSITIVE 35

void riot_police_member_begin_effect(Task *task)
{
    EnemyMember *m = MEMBER(task);
    m->state = RIOT_UPDATE_EFFECT;
    /* each attack steps action_data[0] to the next aim before it fires, so the
     * first aims MEMBER_AIM_DIRECT */
    m->action_data[0] = MEMBER_AIM_LEAD;
    move_member_towards_target(task);
}

void riot_police_member_update_effect(Task *task)
{
    EnemyMember *m = MEMBER(task);

    move_member_towards_target(task);
    enemy_marker_requested = 1;
    if (m->point.flags & ENEMY_ATTACK_PENDING) {
        m->animation = RIOT_ANIM_ENTER;
        m->point.flags &= ~ENEMY_ATTACK_PENDING;
        ++m->action_data[0];
        if (m->action_data[0] >= 3U) {
            m->action_data[0] = 0;
        }
    }
    if (!(m->group->enemy->flags & ENEMY_ATTACK_REQUEST)) {
        m->point.flags &= ~ENEMY_ATTACK_REQUEST;
        m->state = MEMBER_MOVE;
        m->action_timer = 0;
    }
}

#pragma opt_common_subs off
void riot_police_member_motion_enter(Task *task)
{

    if (!MEMBER(task)->started) {
        MEMBER(task)->overlay_frame = 0;
        ++MEMBER(task)->started;
        MEMBER(task)->fade_weight = 0;
    }

    if (MEMBER(task)->point.speed == 0) {
        MEMBER(task)->base = MEMBER(task)->motions[RIOT_CLIP_ENTER];
        MEMBER(task)->frame = MEMBER(task)->overlay_frame;
        MEMBER(task)->overlay = 0;
    } else {
        MEMBER(task)->base = MEMBER(task)->motions[23];
        MEMBER(task)->blend = MEMBER(task)->motions[7];
        MEMBER(task)->frame = MEMBER(task)->blend_frame =
            MEMBER(task)->stride_frame;
        MEMBER(task)->overlay = MEMBER(task)->motions[RIOT_CLIP_ENTER_OVERLAY];
        advance_member_stride(task);
    }
    if (advance_motion(MEMBER(task)->motions[RIOT_CLIP_ENTER],
                       &MEMBER(task)->overlay_frame, 1, MOTION_CLAMP)) {
        MEMBER(task)->animation = RIOT_ANIM_ACTIVE;
    }
}

void riot_police_member_motion_active(Task *task)
{
    int angle;

    if (!MEMBER(task)->started) {
        Vec3 position = MEMBER(task)->point.position;
        MEMBER(task)->action_frame = 0;
        ++MEMBER(task)->started;
        MEMBER(task)->effect_frame = -1;
        position.y += MEMBER_EFFECT_HEIGHT;
        create_member_effect(task, &position, MEMBER(task)->action_data[0]);
        if (!MEMBER(task)->sound) {
            MEMBER(task)->sound =
                play_enemy_sound(task, &MEMBER(task)->point.position, 0x1000c);
        }
    }

    if (MEMBER(task)->point.speed == 0) {
        MEMBER(task)->base = MEMBER(task)->motions[RIOT_CLIP_ACTIVE];
        MEMBER(task)->frame = MEMBER(task)->action_frame;
        angle = signed_angle_difference(MEMBER(task)->point.rotation.y,
                                        MEMBER(task)->previous_yaw);
        if (angle == 0) {
            MEMBER(task)->overlay = 0;
            MEMBER(task)->overlay_frame = 0;
        } else if (angle > 0) {
            MEMBER(task)->overlay =
                MEMBER(task)->motions[RIOT_CLIP_TURN_POSITIVE];
            advance_motion(MEMBER(task)->overlay, &MEMBER(task)->overlay_frame,
                           1, MOTION_LOOP);
        } else {
            MEMBER(task)->overlay =
                MEMBER(task)->motions[RIOT_CLIP_TURN_NEGATIVE];
            advance_motion(MEMBER(task)->overlay, &MEMBER(task)->overlay_frame,
                           1, MOTION_LOOP);
        }
    } else {
        MEMBER(task)->base = MEMBER(task)->motions[23];
        MEMBER(task)->blend = MEMBER(task)->motions[7];
        MEMBER(task)->frame = MEMBER(task)->blend_frame =
            MEMBER(task)->stride_frame;
        MEMBER(task)->overlay = MEMBER(task)->motions[RIOT_CLIP_ACTIVE_OVERLAY];
        MEMBER(task)->overlay_frame = MEMBER(task)->action_frame;
        advance_member_stride(task);
    }
    MEMBER(task)->effect_motion = enemy_shared_motion_c;
    if (advance_motion(MEMBER(task)->motions[RIOT_CLIP_ACTIVE_OVERLAY],
                       &MEMBER(task)->action_frame, 1, MOTION_CLAMP)) {
        MEMBER(task)->animation = RIOT_ANIM_RECOVER;
    }
    if (advance_motion(MEMBER(task)->effect_motion, &MEMBER(task)->effect_frame,
                       1, MOTION_CLAMP)) {
        MEMBER(task)->effect_motion = 0;
    }
}

void riot_police_member_motion_recover(Task *task)
{

    if (!MEMBER(task)->started) {
        MEMBER(task)->overlay_frame = 0;
        ++MEMBER(task)->started;
    }
    if (MEMBER(task)->point.speed == 0) {
        MEMBER(task)->base = MEMBER(task)->motions[RIOT_CLIP_RECOVER];
        MEMBER(task)->frame = MEMBER(task)->overlay_frame;
        MEMBER(task)->overlay = 0;
    } else {
        MEMBER(task)->base = MEMBER(task)->motions[23];
        MEMBER(task)->blend = MEMBER(task)->motions[7];
        MEMBER(task)->frame = MEMBER(task)->blend_frame =
            MEMBER(task)->stride_frame;
        MEMBER(task)->overlay =
            MEMBER(task)->motions[RIOT_CLIP_RECOVER_OVERLAY];
        advance_member_stride(task);
    }
    if (advance_motion(MEMBER(task)->motions[RIOT_CLIP_RECOVER_OVERLAY],
                       &MEMBER(task)->overlay_frame, 1, MOTION_CLAMP)) {
        if (MEMBER(task)->point.speed == 0) {
            MEMBER(task)->animation = MEMBER_ANIM_IDLE;
        } else {
            MEMBER(task)->animation = MEMBER_ANIM_STRIDE;
        }
    }
}
