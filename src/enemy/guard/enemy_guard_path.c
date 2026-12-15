#include "player/player.h"
#include "motion/aim.h"
#include "motion/math.h"
#include "ninja_memory.h"
#include "enemy/guard/enemy_guard.h"
#include "enemy/enemy_tracking.h"

int follow_guard_path(Task *task)
{
    EnemyPath *path = SQUAD(task)->enemy->path;
    Vec3 *position = &SQUAD(task)->next_position;
    Vec3 *point = path->point;
    float *speed = &SQUAD(task)->enemy->speed;
    Vec3 delta;
    Angles angles;
    float distance_sq;

    if (path->index < 0) {
        return 0;
    }
    njMemCopy(&angles, &SQUAD(task)->enemy->rotation, sizeof(angles));
    delta.x = point->x - position->x;
    delta.y = point->y - position->y;
    delta.z = point->z - position->z;
    aim_toward_vector(&angles, &delta, SQUAD(task)->movement->angle_limit);
    distance_sq = delta.x * delta.x + delta.z * delta.z;
    angles_to_vector(&angles, &delta);
    position->x += delta.x * *speed;
    position->y += delta.y * *speed;
    position->z += delta.z * *speed;
    SQUAD(task)->direction = delta;
    SQUAD(task)->angle = angles.y;
    if (distance_sq <= *speed * *speed) {
        SQUAD(task)->enemy->region = path->index;
        SQUAD(task)->enemy->path = path->next;
        if (SQUAD(task)->enemy->path->index < 0) {
            *speed = 0.0F;
        }
        if (!SQUAD(task)->enemy->path->is_crossing &&
            SQUAD(task)->enemy->path->next->index < 0) {
            return 0;
        }
    }
    return 1;
}

float move_guard_to_target(Task *task)
{
    SquadTask *s = (SquadTask *)task;
    Vec3 *position = &s->next_position;
    float *speed = &s->enemy->speed;
    Vec3 *target = s->enemy->target;
    Vec3 delta;
    Angles angles;
    Vec3 next;
    float distance, limit, target_speed;
    int region;

    njMemCopy(&angles, &s->enemy->rotation, sizeof(angles));
    delta.x = target->x - position->x;
    delta.y = 0.0F;
    delta.z = target->z - position->z;
    distance = game_sqrt(delta.x * delta.x + delta.z * delta.z);
    if (s->enemy->leader) {
        target_speed = s->enemy->leader->speed;
        limit = s->movement->spacing;
    } else {
        target_speed = s->enemy->player->speed;
        limit = s->movement->offset;
    }
    if (s->enemy->flags & SQUAD_TIMED_BRAKE) {
        *speed -= s->movement->deceleration;
    } else if (distance < limit) {
        if (distance < s->step) {
            s->step = s->movement->max_step;
            s->angle = angles.y;
            if (target_speed > s->movement->max_speed) {
                *speed = s->movement->max_speed;
            } else {
                *speed = target_speed;
            }
            if (*speed > distance) {
                *speed = distance;
            }
        } else {
            s->step = s->movement->min_step;
            if (*speed > target_speed) {
                *speed -= s->movement->deceleration;
            }
        }
    } else {
        s->step = s->movement->min_step;
        if (s->enemy->flags & ENEMY_ATTACK_REQUEST) {
            adjust_guard_speed(task, s->movement->max_speed);
        } else {
            adjust_guard_speed(task, s->movement->speed);
        }
    }
    if (*speed < 0.0F) {
        *speed = 0.0F;
    }
    if (s->enemy->flags & ENEMY_OBSTACLE) {
        turn_perpendicular(&s->normal, &angles, 1);
    }
    angles.x = 0;
    aim_toward_vector(&angles, &delta, s->movement->angle_limit);
    angles_to_vector(&angles, &delta);
    next.x = position->x + delta.x * *speed;
    next.y = position->y + s->enemy->vertical_speed;
    next.z = position->z + delta.z * *speed;
    region = find_enemy_region(enemy_regions, &next);
    if (region < 0) {
        s->enemy->rotation.y = angles.y;
        return -1.0F;
    }
    s->enemy->region = region;
    *position = next;
    s->direction = delta;
    s->angle = angles.y;
    return distance - *speed;
}
