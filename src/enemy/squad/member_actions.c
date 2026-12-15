#include "timing.h"
#include "enemy/squad/enemy_member.h"

void member_action_start(Task *task)
{
    turn_enemy_member(task);
    MEMBER(task)->point.position = MEMBER(task)->next_position =
        MEMBER(task)->previous = MEMBER(task)->point.goal;
    MEMBER(task)->hits = 0;
    MEMBER(task)->state = MEMBER_WAIT;
    MEMBER(task)->animation = MEMBER_ANIM_WAIT;
    MEMBER(task)->stride_frame = MEMBER(task)->blend_frame =
        MEMBER(task)->overlay_frame = MEMBER(task)->frame = 0;
    MEMBER(task)->point.rotation.x = MEMBER(task)->point.rotation.z = 0;
    MEMBER(task)->arrival_distance = MEMBER(task)->group->movement->min_step;
    MEMBER(task)->turn = 0;
}

void member_action_wait(Task *task)
{
    EnemyMember *m = MEMBER(task);
    if (m->point.flags & ENEMY_STOP_REQUEST) {
        m->state = MEMBER_MOVE;
        m->animation = MEMBER_ANIM_STRIDE;
    } else if (!(m->point.flags & ENEMY_WAIT_PATH)) {
        m->state = MEMBER_WAKE;
        m->animation = MEMBER_ANIM_WAKE;
    } else {
        handle_member_player_hits(task);
    }
}

void member_action_wake(Task *task)
{
    EnemyMember *m = MEMBER(task);
    if (m->frame >= m->base->frames - 1) {
        m->state = MEMBER_MOVE;
        m->animation = MEMBER_ANIM_IDLE;
    }
}

void member_action_move(Task *task)
{
    EnemyMember *m = MEMBER(task);

    move_member_towards_target(task);
    if (m->point.speed == 0 && m->vertical_speed == 0) {
        /* a member still for over a second is marked airborne, so that
         * resolve_member_ground stops skipping its ground hits */
        if (++m->idle_ticks > GAME_TICKS_PER_SECOND) {
            m->point.flags |= ENEMY_AIRBORNE;
            m->idle_ticks = 0;
        }
    } else {
        m->idle_ticks = 0;
    }

    if (m->point.flags & ENEMY_ATTACK_REQUEST) {
        m->state = MEMBER_JUMP;
        m->point.flags &= ~MEMBER_CLOSE_TO_PLAYER;
    } else {
        handle_member_player_hits(task);
        if (m->point.distance < 20) {
            m->point.flags |= MEMBER_CLOSE_TO_PLAYER;
        } else if (((int)m->point.flags & MEMBER_CLOSE_TO_PLAYER) &&
                   m->point.distance < 25) {
            m->point.flags |= MEMBER_CLOSE_TO_PLAYER;
        } else {
            m->point.flags &= ~MEMBER_CLOSE_TO_PLAYER;
        }
    }
}
