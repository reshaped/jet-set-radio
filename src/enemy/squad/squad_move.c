#pragma opt_common_subs off
#include "motion/aim.h"
#include "motion/angles.h"
#include "motion/math.h"
#include "motion/vector.h"
#include "ninja_memory.h"
#include "enemy/squad/squad_member.h"

void move_squad_member(SquadMember *member)
{
    Vec3 delta = member->point.goal;
    float length, speed;
    float x, z, y;
    SquadMovement *movement;

    njSubVector(&delta, &member->point.position);
    if (delta.x == 0.0F && delta.y == 0.0F && delta.z == 0.0F) {
        member->previous_speed = 0.0F;
        member->point.speed = 0.0F;
        return;
    }
    member->previous_yaw = member->point.rotation.y;
    if (member->state == STANCE_LOWER || member->state == STANCE_RAISE) {
        aim_toward_vector(&member->point.rotation, &delta, ANGLE_HALF_TURN);
    } else {
        aim_toward_vector(&member->point.rotation, &delta,
                          member->group->movement->turn_step);
    }
    angles_to_vector(&member->point.rotation, &member->direction);
    if (member->state == STANCE_POLL) {
        /* pitch and yaw only. step_squad_member sets the roll */
        njMemCopy(&member->target_rotation, &member->point.rotation,
                  2 * sizeof(int));
    } else if (member->state != STANCE_WAIT_FOR_RESET) {
        member->target_rotation.x = 0;
        member->target_rotation.y = member->point.rotation.y;
    }
    x = member->direction.x;
    z = member->direction.z;
    y = member->direction.y;
    length = game_sqrt(x * x + y * y + z * z);
    speed = member->group->owner->speed;
    movement = member->group->movement;
    speed += movement->catch_up_speed;
    /* @bug length measures direction, a unit vector, rather than delta. both
     * of squad.c's movements set snap_distance to 1.5, so the test always
     * passes. a member always takes its goal, and the lines below never run */
    if (length < movement->snap_distance) {
        member->point.flags |= MEMBER_CAN_ATTACK;
        member->next_position = member->point.goal;
        member->previous_speed = member->point.speed;
        member->point.speed = member->group->owner->speed;
        return;
    }
    if (speed > length) {
        speed = length * 0.5F;
        member->point.flags |= MEMBER_CAN_ATTACK;
    } else {
        member->point.flags &= ~MEMBER_CAN_ATTACK;
    }
    member->next_position.x =
        member->point.position.x + member->direction.x * speed;
    member->next_position.y =
        member->point.position.y + member->direction.y * speed;
    member->next_position.z =
        member->point.position.z + member->direction.z * speed;
    member->previous_speed = member->point.speed;
    member->point.speed = speed;
}
