#include "enemy/rivals/scene_trio.h"

#define OWNER(task) (TRIO(task)->enemy)

void check_scene_enemy_hits(Task *task)
{
    Hit *hit;
    if (OWNER(task)->flags & ENEMY_HIDDEN) {
        return;
    }
    if (TRIO(task)->state == TRIO_LEAVE ||
        TRIO(task)->state == TRIO_WAIT_FOR_MOTION) {
        resolve_scene_enemy(task);
    }
    if (TRIO(task)->state != TRIO_WAIT_FOR_MOTION &&
        !(OWNER(task)->flags & TRIO_THROWN)) {
        for (hit = TRIO(task)->body_hits; hit; hit = hit->next) {
            if (hit->id == TASK_PLAYER) {
                TRIO(task)->state = TRIO_WAIT_FOR_MOTION;
                TRIO(task)->animation = TRIO_ANIM_REACT;
                if (!(OWNER(task)->flags & TRIO_TURNING)) {
                    TRIO(task)->model = TRIO(task)->turned_model;
                    TRIO(task)->low_model = TRIO(task)->turned_low_model;
                    turn_scene_enemy(task);
                }
                if (!(OWNER(task)->flags & TRIO_THROWN)) {
                    throw_scene_models(task);
                }
            }
        }
    }
}
