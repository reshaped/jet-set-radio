#include "timing.h"
#include "enemy/enemy_movement.h"
#include "enemy/squad/pack.h"

void pack_member_wait(Task *task)
{
    if (MEMBER(task)->point.flags & ENEMY_STOP_REQUEST) {
        MEMBER(task)->state = MEMBER_MOVE;
        MEMBER(task)->animation = DOG_ANIM_MOVE;
    } else if (!(MEMBER(task)->point.flags & ENEMY_WAIT_PATH)) {
        MEMBER(task)->state = MEMBER_WAKE;
        MEMBER(task)->animation = MEMBER_ANIM_WAKE;
    } else if (!(MEMBER(task)->point.flags & MEMBER_CULLED)) {
        MEMBER(task)->point.speed = PACE_SPEED;
        move_pack_member(task);
    } else {
        MEMBER(task)->point.speed = 0;
    }
}
