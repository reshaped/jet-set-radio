#include "timing.h"
#include "runtime.h"
#include "motion/aim.h"
#include "motion/math.h"
#include "motion/vector.h"
#include "ninja_memory.h"
#include "enemy/turban/turban.h"
#include "player/player.h"
#include "enemy/enemy_tracking.h"

/* a turn along an obstacle within this distance of the last one takes
 * turn_side, which then flips. a farther one takes the side nearer Turban's
 * heading */
#define REPEAT_TURN_RANGE 2.0F

int follow_turban_path(Turban *enemy)
{
    Vec3 *position = &enemy->position;
    EnemyPath *path = enemy->owner->path;
    Vec3 *point = path->point;
    float *speed = &enemy->owner->speed;
    Vec3 delta;
    Angles angles;
    float distance_sq;

    if (path->index < 0) {
        return 0;
    }
    njMemCopy(&angles, &enemy->owner->rotation, sizeof(angles));
    delta.x = point->x - position->x;
    angles.x = 0;
    delta.y = 0.0F;
    delta.z = point->z - position->z;
    aim_toward_vector(&angles, &delta, enemy->settings->turn_limit);
    distance_sq = delta.x * delta.x + delta.z * delta.z;
    angles_to_vector(&angles, &delta);
    position->x += delta.x * *speed;
    position->y += enemy->owner->vertical_speed;
    position->z += delta.z * *speed;
    if (find_enemy_region(enemy_regions, &enemy->owner->position) >= 0) {
        enemy->last_valid_position = enemy->owner->position;
    }
    if (distance_sq <= *speed * *speed) {
        enemy->owner->region = path->index;
        enemy->owner->path = path->next;
        if (enemy->owner->path->index < 0) {
            *speed = 0.0F;
        }
        if (!enemy->owner->path->is_crossing &&
            enemy->owner->path->next->index < 0) {
            return 0;
        }
    }
    return 1;
}

float move_turban_to_target(Turban *enemy)
{
    Vec3 *position = &enemy->position;
    Vec3 *target = enemy->owner->target;
    float *speed = &enemy->owner->speed;
    Vec3 delta, next;
    float distance, limit, target_speed;
    int region;

    delta.x = target->x - position->x;
    delta.y = 0.0F;
    delta.z = target->z - position->z;
    distance = game_sqrt(delta.x * delta.x + delta.z * delta.z);
    limit = enemy->settings->brake_distance;
    target_speed = fabsf(enemy->owner->player->speed);
    if (distance < limit) {
        *speed -= enemy->settings->deceleration;
        if (*speed < 0.0F) {
            *speed = 0.0F;
        }
        if (*speed > target_speed) {
            *speed -= enemy->settings->deceleration;
            if (*speed < target_speed) {
                *speed = target_speed;
            }
        }
    }
    if (distance < enemy->settings->stop_distance) {
        return 0.0F;
    }
    enemy->unused_yaw = enemy->owner->rotation.y;
    if (enemy->turn_delay <= 0) {
        if (enemy->owner->flags & ENEMY_OBSTACLE) {
            if (njDistanceP2P(&enemy->owner->position, &enemy->last_turn) >
                REPEAT_TURN_RANGE) {
                turn_perpendicular(&enemy->normal, &enemy->owner->rotation, 1);
            } else {
                turn_perpendicular(&enemy->normal, &enemy->owner->rotation,
                                   enemy->turn_side);
                enemy->turn_side = !enemy->turn_side;
            }
            enemy->turn_delay = GAME_TICKS_PER_SECOND / 2;
            enemy->last_turn = enemy->owner->position;
        } else {
            aim_toward_vector(&enemy->owner->rotation, &delta,
                              enemy->settings->turn_limit);
        }
    } else {
        --enemy->turn_delay;
    }
    angles_to_vector(&enemy->owner->rotation, &delta);
    enemy->direction = delta;
    next.x = delta.x * *speed + position->x;
    next.y = position->y + enemy->owner->vertical_speed;
    next.z = delta.z * *speed + position->z;
    if (enemy->state != TURBAN_RETURN_TO_REGION) {
        region = find_enemy_region(enemy_regions, &next);
        if (region < 0) {
            return -1.0F;
        }
        enemy->last_valid_position = enemy->owner->position;
        enemy->owner->region = region;
    }
    *position = next;
    return distance - *speed;
}
