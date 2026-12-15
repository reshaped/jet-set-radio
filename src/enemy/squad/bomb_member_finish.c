#include "enemy/squad/bomb_member.h"

void bomb_member_noop(Task *task)
{
}

void bomb_member_recover(Task *task)
{
    EnemyMember *m = MEMBER(task);

    handle_member_player_hits(task);
    if (!(m->point.flags & ENEMY_TARGET_COMPLETE)) {
        m->state = BOMB_APPROACH;
        m->animation = MEMBER_ANIM_IDLE;
    }
}

void register_bomb_member_segment(Task *task)
{
    EnemyMember *m = MEMBER(task);
    Vec3 top = m->point.position;

    top.y += 20.0F;
    m->segment->tag = 63;
    register_segment(m->segment, &top, &m->point.position, 0, task->id, 3);
}
