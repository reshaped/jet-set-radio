#include "timing.h"
#include "motion/aim.h"
#include "motion/angles.h"
#include "motion/math.h"
#include "motion/vector.h"
#include "ninja_memory.h"
#include "enemy/squad/enemy_member.h"

/* a detour within this distance of the last one takes turn_side */
#define REPEAT_TURN_RANGE 2

#pragma opt_common_subs off
#pragma opt_propagation off
float move_member_towards_target(Task *task)
{
    Vec3 *target;
    Vec3 *position;
    float *speed;
    SquadTask *group;
    EnemyMovement *movement;
    Vec3 delta;
    Angles angles;
    float distance, target_speed, faster;
    int angle, difference, limit;

    MEMBER(task)->point.flags &= ~MEMBER_CAN_ATTACK;
    position = &MEMBER(task)->next_position;
    target = &MEMBER(task)->point.goal;
    speed = &MEMBER(task)->point.speed;
    njMemCopy(&angles, &MEMBER(task)->point.rotation, sizeof(angles));
    angles.x = 0;
    delta.x = target->x - position->x;
    delta.y = 0;
    delta.z = target->z - position->z;
    distance = game_sqrt(delta.x * delta.x + delta.z * delta.z);
    group = MEMBER(task)->group;
    movement = group->movement;
    /* within spacing of its goal, a member faster than the squad slows. once it
     * arrives it takes up the squad's speed. it turns toward the skater once it
     * arrives or stops */
    if (distance < movement->spacing) {
        target_speed = group->enemy->speed;
        if (distance < MEMBER(task)->arrival_distance) {
            MEMBER(task)->arrival_distance = movement->max_step;
            *speed = target_speed;
            distance -= 1;
            if (distance < 0) {
                distance = 0;
            }
            if (*speed > distance) {
                *speed = distance;
            }
            delta.x = PLAYER_POSITION(MEMBER(task)->group).x - position->x;
            delta.y = 0;
            delta.z = PLAYER_POSITION(MEMBER(task)->group).z - position->z;
        } else {
            MEMBER(task)->arrival_distance = movement->min_step;
            if (*speed > target_speed) {
                *speed -= MEMBER(task)->group->movement->deceleration;
                if (*speed < 0) {
                    *speed = 0;
                }
            } else if (*speed == 0) {
                delta.x = PLAYER_POSITION(MEMBER(task)->group).x - position->x;
                delta.y = 0;
                delta.z = PLAYER_POSITION(MEMBER(task)->group).z - position->z;
            }
        }
    } else if (!(MEMBER(task)->point.flags & ENEMY_AIRBORNE)) {
        MEMBER(task)->arrival_distance = movement->min_step;
        group = MEMBER(task)->group;
        if (group->enemy->flags & ENEMY_ATTACK_REQUEST) {
            target_speed = group->movement->max_speed;
        } else {
            target_speed = group->movement->speed;
        }
        movement = group->movement;
        faster = target_speed + movement->speed_change;
        if (distance - movement->margin > faster) {
            target_speed = faster;
        }
        adjust_member_speed(task, target_speed);
    }
    if (distance < MEMBER(task)->group->movement->margin) {
        MEMBER(task)->point.flags |= MEMBER_CAN_ATTACK;
    }

    /* a detour holds for half a second before the member steers again. a
     * detour farther than REPEAT_TURN_RANGE from the last takes the side
     * nearer the member's heading. a nearer one takes turn_side, which then
     * flips */
    if (MEMBER(task)->detour_ticks <= 0) {
        if (MEMBER(task)->point.flags & ENEMY_OBSTACLE) {
            if (njDistanceP2P(&MEMBER(task)->point.position,
                              &MEMBER(task)->detour_position) >
                REPEAT_TURN_RANGE) {
                turn_perpendicular(&MEMBER(task)->normal, &angles, 1);
            } else {
                turn_perpendicular(&MEMBER(task)->normal, &angles,
                                   MEMBER(task)->turn_side);
                MEMBER(task)->turn_side = !MEMBER(task)->turn_side;
            }
            MEMBER(task)->detour_ticks = GAME_TICKS_PER_SECOND / 2;
            MEMBER(task)->detour_position = MEMBER(task)->point.position;
        } else {
            angle = game_angle(delta.x, delta.z);
            difference = signed_angle_difference(angles.y, angle);
            difference = difference < 0 ? -difference : difference;
            if (MEMBER(task)->turn > difference) {
                MEMBER(task)->turn = difference;
            } else {
                MEMBER(task)->turn =
                    step_angle(MEMBER(task)->turn, difference,
                               MEMBER(task)->group->movement->angle_step);
                limit = MEMBER(task)->group->movement->angle_limit;
                if (MEMBER(task)->turn > limit) {
                    MEMBER(task)->turn = limit;
                }
            }
            angles.y = step_angle(angles.y, angle, MEMBER(task)->turn);
        }
    } else {
        --MEMBER(task)->detour_ticks;
    }

    angles_to_vector(&angles, &delta);
    if (*speed == 0) {
        MEMBER(task)->point.rotation.y = angles.y;
    } else {
        position->x += delta.x * *speed;
        position->z += delta.z * *speed;
    }
    position->y += MEMBER(task)->vertical_speed;
    return distance - *speed;
}
