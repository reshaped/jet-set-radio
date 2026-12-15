#include "motion/aim.h"
#include "motion/angles.h"
#include "motion/vector.h"
#include "ninja_memory.h"
#include "enemy/beam/beam.h"
#include "player/player.h"

void beam_wait_for_reset(Task *task)
{
    if (BEAM(task)->animation != SNIPER_ANIM_FIRE) {
        BEAM(task)->state = SNIPER_CHECK_PATH;
        njMemCopy(&BEAM(task)->rotation, &BEAM(task)->owner->rotation,
                  sizeof(Angles));
    }
}

void beam_aim_retreat(Task *task)
{
    Vec3 delta = BEAM(task)->owner->position;
    Angles angles;
    njSubVector(&delta, &BEAM(task)->owner->player->position);
    /* @bug with the skater less than 0.1 from the sniper on both x and z,
     * aim_toward_vector leaves angles unset, and target_yaw takes whatever
     * the stack held */
    aim_toward_vector(&angles, &delta, ANGLE_HALF_TURN);
    BEAM(task)->target_yaw = angles.y;
    BEAM(task)->state = SNIPER_TURN_RETREAT;
}

void beam_turn_retreat(Task *task)
{
    BEAM(task)->owner->rotation.y =
        step_angle(BEAM(task)->owner->rotation.y, BEAM(task)->target_yaw,
                   enemy_beam_settings.turn_step);
    if (BEAM(task)->animation != SNIPER_ANIM_BEGIN_RETREAT) {
        BEAM(task)->state = SNIPER_MOVE_RETREAT;
        BEAM(task)->next_position = BEAM(task)->owner->position;
        BEAM(task)->owner->timer = 0;
    }
    BEAM(task)->rotation.y = BEAM(task)->owner->rotation.y;
}

void beam_move_retreat(Task *task)
{
    if (BEAM(task)->owner->flags & SNIPER_CULLED) {
        BEAM(task)->owner->flags |= ENEMY_DEPARTED;
        delete_task(task);
    } else {
        move_beam_task(task);
    }
    BEAM(task)->rotation.y = BEAM(task)->owner->rotation.y;
}

void check_beam_state(Task *task)
{
    Hit *hit;

    if (BEAM(task)->owner->flags & ENEMY_HIDDEN) {
        return;
    }
    if (BEAM(task)->state == SNIPER_MOVE_RETREAT) {
        check_beam_ground(task);
    } else if (BEAM(task)->state != SNIPER_TRACK) {
        for (hit = BEAM(task)->hits; hit; hit = hit->next) {
            if (hit->id == TASK_PLAYER) {
                BEAM(task)->state = SNIPER_AIM_RETREAT;
                BEAM(task)->animation = SNIPER_ANIM_BEGIN_RETREAT;
            }
        }
    }
}
