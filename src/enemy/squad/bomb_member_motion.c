#pragma opt_common_subs off
#include "enemy/enemy_resources.h"
#include "enemy/squad/bomb_member.h"

void bomb_member_motion_extra(Task *task)
{
    BombMember *bomber = BOMB_MEMBER(task);
    EnemyMember *m = &bomber->member;

    if (!MEMBER(task)->started) {
        bomber->extra_motion = bomb_extra_motion;
        bomber->extra_frame = 0;
        ++m->started;
    } else if (bomber->extra_motion &&
               advance_motion(bomber->extra_motion, &bomber->extra_frame, 1,
                              MOTION_CLAMP)) {
        bomber->extra_motion = 0;
        m->point.flags |= ENEMY_DEPARTED;
        if (m->point.previous) {
            m->point.previous->next = m->point.next;
            if (m->point.next) {
                m->point.next->previous = m->point.previous;
            }
        } else {
            m->group->enemy->chain = m->point.next;
            if (m->point.next) {
                m->point.next->previous = 0;
            } else {
                m->group->enemy->flags |= ENEMY_DEPARTED;
            }
        }
        delete_task(&bomber->member.task);
    }
}

void bomb_member_motion_loop(Task *task)
{
    EnemyMember *m = MEMBER(task);
    if (!m->started) {
        m->base = m->motions[3];
        m->frame = 0;
        ++m->started;
    } else {
        advance_motion(m->base, &m->frame, 1, MOTION_LOOP);
    }
}
