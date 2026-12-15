#include "player/player.h"
#include "runtime.h"
#include "motion/aim.h"
#include "motion/math.h"
#include "motion/vector.h"
#include "ninja_memory.h"
#include "enemy/squad/enemy_squad.h"
#include "enemy/enemy_tracking.h"

int follow_squad_path(Task *task)
{
    Vec3 *position = &SQUAD(task)->next_position;
    EnemyPath *path = SQUAD(task)->enemy->path;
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
    angles.x = 0;
    delta.y = 0.0F;
    delta.z = point->z - position->z;
    aim_toward_vector(&angles, &delta, SQUAD(task)->movement->angle_limit);
    distance_sq = delta.x * delta.x + delta.z * delta.z;
    angles_to_vector(&angles, &delta);
    position->x += delta.x * *speed;
    position->y += SQUAD(task)->enemy->vertical_speed;
    position->z += delta.z * *speed;
    SQUAD(task)->direction = delta;
    SQUAD(task)->angle = angles.y;
    if (find_enemy_region(enemy_regions, &SQUAD(task)->enemy->position) >= 0) {
        SQUAD(task)->last = SQUAD(task)->enemy->position;
    }
    if (distance_sq <= *speed * *speed) {
        SQUAD(task)->enemy->region = path->index;
        SQUAD(task)->enemy->path = path->next;
        if (SQUAD(task)->enemy->path->index < 0) {
            *speed = 0.0F;
        }
        /* only the port tests next for null. paths are rings from
         * allocate_enemy_path, so neither build meets one */
        if (!SQUAD(task)->enemy->path->is_crossing &&
#ifdef NONMATCHING
            (!SQUAD(task)->enemy->path->next ||
             SQUAD(task)->enemy->path->next->index < 0)) {
#else
            SQUAD(task)->enemy->path->next->index < 0) {
#endif
            return 0;
        }
    }
    return 1;
}

float move_squad_to_target(Task *task)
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
        target_speed = fabsf(s->enemy->player->speed);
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
                if (*speed < target_speed) {
                    *speed = target_speed;
                }
            }
        }
    } else {
        s->step = s->movement->min_step;
        if (s->enemy->flags & ENEMY_ATTACK_REQUEST) {
            adjust_squad_speed(task, s->movement->max_speed);
        } else {
            adjust_squad_speed(task, s->movement->speed);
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
    s->last = s->enemy->position;
    s->enemy->region = region;
    *position = next;
    s->direction = delta;
    s->angle = angles.y;
    return distance - *speed;
}

void return_squad_to_region(Task *task)
{
    SquadTask *s = (SquadTask *)task;
    Vec3 *target = s->enemy->target;
    Vec3 *position = &s->next_position;
    float *speed = &s->enemy->speed;
    Vec3 delta;
    Angles angles;
    Vec3 next;

    /* unlike move_squad_to_target, this steps even where the next position
     * lies outside every region of enemy_regions. it leaves enemy->region as
     * it was */
    njMemCopy(&angles, &s->enemy->rotation, sizeof(angles));
    delta.x = target->x - position->x;
    delta.y = 0.0F;
    delta.z = target->z - position->z;
    adjust_squad_speed(task, s->movement->speed);
    if (s->enemy->flags & ENEMY_OBSTACLE) {
        turn_perpendicular(&s->normal, &angles, 1);
    }
    angles.x = 0;
    aim_toward_vector(&angles, &delta, s->movement->angle_limit);
    angles_to_vector(&angles, &delta);
    next.x = position->x + delta.x * *speed;
    next.y = position->y + s->enemy->vertical_speed;
    next.z = position->z + delta.z * *speed;
    s->last = s->enemy->position;
    *position = next;
    s->direction = delta;
    s->angle = angles.y;
}

void choose_squad_target(Task *task)
{
    EnemyLink *link;
    EnemyTask *enemy = SQUAD(task)->enemy;
    EnemyTask *leader, *follower;
    float own, other;

    /* only the port returns from a squad with a leader. both callers pass
     * squads without one */
#ifdef NONMATCHING
    if (enemy->leader) {
        return;
    }
#endif
    link = enemy_lists[enemy->type];
    while (link) {
        if (link->enemy == enemy ||
            (link->enemy->flags &
             (ENEMY_WAIT_PATH | ENEMY_ATTACK_REQUEST | ENEMY_ATTACK_DISPATCHED |
              ENEMY_STOP_REQUEST | SQUAD_TIMED_BRAKE | SQUAD_ATTACK_ACTIVE))) {
            link = link->next;
            continue;
        }
        if (!link->enemy->leader && link->enemy->region == enemy->region) {
            own = njDistanceP2P(&enemy->position, &enemy->player->position);
            other = njDistanceP2P(&link->enemy->position,
                                  &PLAYER_POSITION(SQUAD(task)));
            if (own <= other) {
                leader = SQUAD(task)->enemy;
                follower = link->enemy;
            } else {
                leader = link->enemy;
                follower = SQUAD(task)->enemy;
            }
            while (leader->follower) {
                leader = leader->follower;
            }
            leader->follower = follower;
            follower->leader = leader;
            follower->target = &leader->goal;
            break;
        }
        link = link->next;
    }
}
