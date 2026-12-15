#include "timing.h"
#include "runtime.h"
#include "motion/aim.h"
#include "motion/math.h"
#include "motion/vector.h"
#include "ninja_memory.h"
#include "enemy/onishima/onishima.h"
#include "player/player.h"
#include "enemy/enemy_tracking.h"

/* a wall turn within this distance of the last one takes turn_side */
#define REPEAT_TURN_RANGE 2.0F

int follow_onishima_path(Task *task)
{
    Vec3 *position = &ONISHIMA(task)->next_position;
    EnemyPath *path = ONISHIMA(task)->owner->path;
    Vec3 *point = path->point;
    float *speed = &ONISHIMA(task)->owner->speed;
    Vec3 delta;
    Angles angles;
    float distance_sq;

    if (path->index < 0) {
        return 0;
    }
    njMemCopy(&angles, &ONISHIMA(task)->owner->rotation, sizeof(angles));
    delta.x = point->x - position->x;
    angles.x = 0;
    delta.y = 0.0F;
    delta.z = point->z - position->z;
    aim_toward_vector(&angles, &delta, ONISHIMA(task)->movement->angle_limit);
    distance_sq = delta.x * delta.x + delta.z * delta.z;
    angles_to_vector(&angles, &delta);
    position->x += delta.x * *speed;
    position->y += ONISHIMA(task)->owner->vertical_speed;
    position->z += delta.z * *speed;
    if (find_enemy_region(enemy_regions, &ONISHIMA(task)->owner->position) >=
        0) {
        ONISHIMA(task)->last_valid_position = ONISHIMA(task)->owner->position;
    }
    if (distance_sq <= *speed * *speed) {
        ONISHIMA(task)->owner->region = path->index;
        ONISHIMA(task)->owner->path = path->next;
        if (ONISHIMA(task)->owner->path->index < 0) {
            *speed = 0.0F;
        }
        if (!ONISHIMA(task)->owner->path->is_crossing &&
            ONISHIMA(task)->owner->path->next->index < 0) {
            return 0;
        }
    }
    return 1;
}

float move_onishima_to_target(Task *task)
{
    Vec3 *position = &ONISHIMA(task)->next_position;
    Vec3 *target = ONISHIMA(task)->owner->target;
    float *speed = &ONISHIMA(task)->owner->speed;
    Vec3 delta, next;
    float distance, limit, target_speed;
    int region;

    delta.x = target->x - position->x;
    delta.y = 0.0F;
    delta.z = target->z - position->z;
    distance = game_sqrt(delta.x * delta.x + delta.z * delta.z);
    /* a chase brakes toward the skater's speed within movement->offset of
     * the target. anything else brakes toward 0 within movement->spacing */
    if (ONISHIMA(task)->owner->flags & ONISHIMA_CHASING) {
        limit = ONISHIMA(task)->movement->offset;
        target_speed = fabsf(ONISHIMA(task)->owner->player->speed);
    } else {
        limit = ONISHIMA(task)->movement->spacing;
        target_speed = 0.0F;
    }
    if (distance < limit) {
        *speed -= ONISHIMA(task)->movement->deceleration;
        if (*speed < 0.0F) {
            *speed = 0.0F;
        }
        if (*speed > target_speed) {
            *speed -= ONISHIMA(task)->movement->deceleration;
            if (*speed < target_speed) {
                *speed = target_speed;
            }
        }
    }
    if (distance < ONISHIMA(task)->movement->min_step) {
        return 0.0F;
    }
    ONISHIMA(task)->yaw_before_turn = ONISHIMA(task)->owner->rotation.y;
    if (ONISHIMA(task)->turn_delay <= 0) {
        /* at a wall the heading turns along normal, and then holds for half
         * a second. a wall turn farther than REPEAT_TURN_RANGE from the
         * last one takes the side nearer his heading. a nearer one takes
         * turn_side, which then flips */
        if (ONISHIMA(task)->owner->flags & ENEMY_OBSTACLE) {
            if (njDistanceP2P(&ONISHIMA(task)->owner->position,
                              &ONISHIMA(task)->last_turn) > REPEAT_TURN_RANGE) {
                turn_perpendicular(&ONISHIMA(task)->normal,
                                   &ONISHIMA(task)->owner->rotation, 1);
            } else {
                turn_perpendicular(&ONISHIMA(task)->normal,
                                   &ONISHIMA(task)->owner->rotation,
                                   ONISHIMA(task)->turn_side);
                ONISHIMA(task)->turn_side = !ONISHIMA(task)->turn_side;
            }
            ONISHIMA(task)->turn_delay = GAME_TICKS_PER_SECOND / 2;
            ONISHIMA(task)->last_turn = ONISHIMA(task)->owner->position;
        } else {
            aim_toward_vector(&ONISHIMA(task)->owner->rotation, &delta,
                              ONISHIMA(task)->movement->angle_limit);
        }
    } else {
        --ONISHIMA(task)->turn_delay;
    }
    angles_to_vector(&ONISHIMA(task)->owner->rotation, &delta);
    next.x = delta.x * *speed + position->x;
    next.y = position->y + ONISHIMA(task)->owner->vertical_speed;
    next.z = delta.z * *speed + position->z;
    if (ONISHIMA(task)->state != ONISHIMA_RETURN_TO_REGION) {
        region = find_enemy_region(enemy_regions, &next);
        if (region < 0) {
            return -1.0F;
        }
        ONISHIMA(task)->last_valid_position = ONISHIMA(task)->owner->position;
        ONISHIMA(task)->owner->region = region;
    }
    *position = next;
    return distance - *speed;
}
