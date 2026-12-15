#include "timing.h"
#include "motion/aim.h"
#include "motion/angles.h"
#include "enemy/squad/enemy_member.h"

void member_action_fall(Task *task)
{
    MEMBER(task)->next_position.y += MEMBER(task)->vertical_speed;
    if (MEMBER(task)->point.flags & ENEMY_ATTACK_PENDING) {
        MEMBER(task)->state = MEMBER_RELEASE_GRAB;
        MEMBER(task)->animation = MEMBER_ANIM_RELEASE_GRAB;
    }
}

void member_action_release_grab(Task *task)
{
    MEMBER(task)->next_position.y += MEMBER(task)->vertical_speed;
    if (!(MEMBER(task)->point.flags & ENEMY_STOP_REQUEST) &&
        member_touches_player(task)) {
        MEMBER(task)->animation = MEMBER_ANIM_HOLD_GRAB;
        MEMBER(task)->point.flags |= MEMBER_ATTACHED;
    } else {
        MEMBER(task)->animation = MEMBER_ANIM_RELEASE_GRAB;
        MEMBER(task)->point.flags |= MEMBER_RECOVERING;
        MEMBER(task)->point.flags &= ~MEMBER_ATTACHED;
        if (MEMBER(task)->frame == MEMBER(task)->base->frames - 1) {
            MEMBER(task)->state = MEMBER_APPROACH;
            MEMBER(task)->animation = MEMBER_ANIM_STRIDE;
            MEMBER(task)->point.flags &= ~MEMBER_RECOVERING;
            MEMBER(task)->action_timer = 0;
        }
    }
}

/* an approach that hasn't closed to the movement's spacing gives up after
 * this many ticks */
#define APPROACH_TIMEOUT (10 * GAME_TICKS_PER_SECOND)

void member_action_approach(Task *task)
{
    EnemyMember *m = MEMBER(task);
    float distance = move_member_towards_target(task);
    if (distance <= m->group->movement->spacing ||
        m->action_timer++ > APPROACH_TIMEOUT) {
        m->point.flags &= ~(ENEMY_ATTACK_PENDING | ENEMY_ATTACK_REQUEST);
        m->state = MEMBER_MOVE;
        m->action_timer = 0;
    }
}

void member_action_decelerate(Task *task)
{
    EnemyMember *m = MEMBER(task);
    if (m->point.speed != 0) {
        move_member_towards_target(task);
        m->point.speed -= m->group->movement->deceleration;
        if (m->point.speed < 0) {
            m->point.speed = 0;
        }
    }
    if (!(m->group->enemy->flags & SQUAD_TIMED_BRAKE) ||
        (m->point.flags & ENEMY_STOP_REQUEST)) {
        m->state = MEMBER_MOVE;
        m->animation = MEMBER_ANIM_IDLE;
    } else {
        handle_member_player_hits(task);
    }
}

/* a member hit into a slide loses 30 km/h a second until it stops */
#define SLIDE_DECELERATION (0.0925926F * MOTION_STEP * MOTION_STEP)

/* action is the slide's animation. once the member's animation moves off it,
 * the member takes recover as both its state and its animation. enum
 * MemberAction and enum MemberAnimation give 10 to 15 to the same slides and
 * recoveries. reverse turns the member from its slide direction: 0 faces it,
 * and ANGLE_HALF_TURN backs into it */
static inline void slide_member(Task *task, int action, int recover,
                                int reverse)
{
    if (MEMBER(task)->point.speed != 0) {
        int offset = reverse;
        MEMBER(task)->next_position.x +=
            MEMBER(task)->direction.x * MEMBER(task)->point.speed;
        MEMBER(task)->next_position.y += MEMBER(task)->vertical_speed;
        MEMBER(task)->next_position.z +=
            MEMBER(task)->direction.z * MEMBER(task)->point.speed;
        MEMBER(task)->point.rotation.y = MEMBER(task)->saved_yaw + offset;
        aim_toward_vector(&MEMBER(task)->point.rotation,
                          &MEMBER(task)->direction, 0x38e);
        if (reverse) {
            MEMBER(task)->point.rotation.y -= reverse;
        }
        MEMBER(task)->saved_yaw = MEMBER(task)->point.rotation.y;
        MEMBER(task)->point.speed -= SLIDE_DECELERATION;
        if (MEMBER(task)->point.speed < 0) {
            MEMBER(task)->point.speed = 0;
        }
    }
    if (MEMBER(task)->animation != action) {
        MEMBER(task)->state = recover;
        MEMBER(task)->animation = recover;
        MEMBER(task)->point.speed = 0;
        MEMBER(task)->point.flags &= ~MEMBER_GRABBING;
        MEMBER(task)->next_position = MEMBER(task)->point.position;
    }
}

static inline void recover_member(Task *task, int recover)
{
    EnemyMember *m = MEMBER(task);
    m->next_position.y += m->vertical_speed;
    if (m->animation != recover) {
        m->point.flags &= ~MEMBER_RECOVERING;
        if (m->point.flags & ENEMY_WAIT_PATH) {
            m->state = MEMBER_WAIT;
            m->animation = MEMBER_ANIM_WAIT;
        } else if (m->group->enemy->flags & SQUAD_TIMED_BRAKE) {
            m->state = MEMBER_DECELERATE;
            m->animation = MEMBER_ANIM_SLOW;
        } else {
            m->state = MEMBER_MOVE;
            m->animation = MEMBER_ANIM_IDLE;
        }
    }
}

void member_action_slide_forward_a(Task *task)
{
    slide_member(task, MEMBER_ANIM_SLIDE_FORWARD_A, MEMBER_RECOVER_FORWARD, 0);
}

void member_action_slide_forward_b(Task *task)
{
    slide_member(task, MEMBER_ANIM_SLIDE_FORWARD_B, MEMBER_RECOVER_FORWARD, 0);
}

void member_action_recover_forward(Task *task)
{
    recover_member(task, MEMBER_RECOVER_FORWARD);
}

#pragma opt_common_subs off
#pragma opt_propagation off
void member_action_slide_reverse_a(Task *task)
{
    slide_member(task, MEMBER_ANIM_SLIDE_REVERSE_A, MEMBER_RECOVER_REVERSE,
                 ANGLE_HALF_TURN);
}

void member_action_slide_reverse_b(Task *task)
{
    slide_member(task, MEMBER_ANIM_SLIDE_REVERSE_B, MEMBER_RECOVER_REVERSE,
                 ANGLE_HALF_TURN);
}

#pragma opt_common_subs reset
#pragma opt_propagation reset
void member_action_recover_reverse(Task *task)
{
    recover_member(task, MEMBER_RECOVER_REVERSE);
}
