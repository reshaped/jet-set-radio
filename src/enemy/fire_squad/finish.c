#include "enemy/enemy_groups.h"
#include "enemy/fire_squad/trail.h"

#pragma opt_common_subs off
void fire_squad_member_motion_finish_trail(Task *task)
{
    if (!MEMBER(task)->started) {
        MEMBER(task)->base = MEMBER(task)->motions[FIRE_CLIP_FINISH_TRAIL];
        ++MEMBER(task)->started;
    } else if (advance_motion(MEMBER(task)->base, &MEMBER(task)->frame, 1,
                              MOTION_CLAMP)) {
        if (FIRE_SQUAD_MEMBER(task)->trail) {
            if (FIRE_SQUAD_MEMBER(task)->trail->flags & TRAIL_FINISHED) {
                delete_task(&FIRE_SQUAD_MEMBER(task)->trail->task);
                FIRE_SQUAD_MEMBER(task)->trail = 0;
                if (MEMBER(task)->point.flags & ENEMY_WAIT_PATH) {
                    MEMBER(task)->animation = MEMBER_ANIM_WAIT;
                } else {
                    MEMBER(task)->animation = MEMBER_ANIM_IDLE;
                }
            }
        } else {
            if (MEMBER(task)->point.flags & ENEMY_WAIT_PATH) {
                MEMBER(task)->animation = MEMBER_ANIM_WAIT;
            } else {
                MEMBER(task)->animation = MEMBER_ANIM_IDLE;
            }
        }
    }
}

void fire_squad_member_motion_loop(Task *task)
{
    if (!MEMBER(task)->started) {
        MEMBER(task)->base = MEMBER(task)->motions[FIRE_CLIP_LOOP];
        MEMBER(task)->frame = 0;
        ++MEMBER(task)->started;
    } else {
        advance_motion(MEMBER(task)->base, &MEMBER(task)->frame, 1,
                       MOTION_LOOP);
    }
}
