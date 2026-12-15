#include "enemy/rivals/scene_trio.h"

void scene_trio_start(Task *task)
{
    angles_to_vector(&TRIO(task)->enemy->rotation, &TRIO(task)->direction);
    /* every other flag clears, ENEMY_HIDDEN among them */
    TRIO(task)->enemy->flags = TRIO_CULLED;
    TRIO(task)->state = TRIO_TRY_TURN;
    TRIO(task)->enemy->timer = 0;
    TRIO(task)->position = TRIO(task)->previous = TRIO(task)->origin =
        TRIO(task)->enemy->position;
    TRIO(task)->stride = 0;
    TRIO(task)->vertical_speed = 0;
    TRIO(task)->sound = 0;
    query_target(&TRIO(task)->enemy->position, &TRIO(task)->target);
}

void scene_trio_poll_flags(Task *task)
{
    if (TRIO(task)->enemy->flags & TRIO_CULLED) {
        TRIO(task)->enemy->flags &= ~ENEMY_HIDDEN;
        TRIO(task)->state = TRIO_TRY_TURN;
        TRIO(task)->enemy->timer = 0;
    } else if (TRIO(task)->enemy->flags & ENEMY_STOP_REQUEST) {
        TRIO(task)->enemy->flags |= ENEMY_DEPARTED;
        delete_task(task);
    }
}

#pragma opt_common_subs off
void scene_trio_try_turn(Task *task)
{
    if ((TRIO(task)->enemy->flags & ENEMY_STOP_REQUEST) ||
        poll_enemy_trigger(TRIO(task)->enemy)) {
        TRIO(task)->state = TRIO_TURN_AND_MOVE;
        TRIO(task)->animation = TRIO_ANIM_MOVE;
        turn_scene_enemy(task);
        TRIO(task)->model = TRIO(task)->turned_model;
        TRIO(task)->low_model = TRIO(task)->turned_low_model;
        TRIO(task)->enemy->rotation.x = TRIO(task)->enemy->rotation.z = 0;
        if (TRIO(task)->sound) {
            delete_task(&TRIO(task)->sound->task);
            TRIO(task)->sound = 0;
        }
    }
}

#pragma opt_common_subs reset
void scene_trio_turn_and_move(Task *task)
{
    TRIO(task)->enemy->rotation.y =
        step_angle(TRIO(task)->enemy->rotation.y, TRIO(task)->yaw,
                   scene_enemy_action_settings.turn_limit);
    if (TRIO(task)->enemy->rotation.y == TRIO(task)->yaw) {
        TRIO(task)->state = TRIO_LEAVE;
    }
    move_scene_enemy(task);
}

void scene_trio_move_or_delete(Task *task)
{
    if (TRIO(task)->enemy->flags & TRIO_CULLED) {
        TRIO(task)->enemy->flags |= ENEMY_DEPARTED;
        delete_task(task);
    } else {
        move_scene_enemy(task);
    }
}

void scene_trio_wait_for_motion(Task *task)
{
    TRIO(task)->enemy->rotation.y =
        step_angle(TRIO(task)->enemy->rotation.y, TRIO(task)->yaw,
                   scene_enemy_action_settings.turn_limit);
    if (TRIO(task)->animation != TRIO_ANIM_REACT) {
        TRIO(task)->state = TRIO_LEAVE;
    }
}
