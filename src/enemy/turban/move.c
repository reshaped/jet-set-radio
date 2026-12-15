#include "runtime.h"
#include "motion/aim.h"
#include "motion/vector.h"
#include "enemy/turban/turban.h"
#include "enemy/enemy_tracking.h"
#include "player/player.h"

/* ANGLE_HALF_TURN as a float, the angle between opposite directions */
#define OPPOSITE_ANGLE 32768.0F

/* how far step_turban_jump moves Turban off an obstacle, along normal */
#define OBSTACLE_STEP 3.0F

void accelerate_turban(Turban *enemy, float speed)
{
    if (enemy->owner->speed < speed) {
        enemy->owner->speed += enemy->settings->acceleration;
        if (enemy->owner->speed > speed) {
            enemy->owner->speed = speed;
        }
    } else {
        enemy->owner->speed = speed;
    }
}

void rest_turban_if_due(Turban *enemy)
{
    if (enemy->owner->timer++ < enemy->settings->active_ticks) {
        return;
    }
    enemy->owner->flags |= TURBAN_RESTING;
    enemy->previous_state = enemy->state;
    enemy->state = TURBAN_REST;
    enemy->owner->timer = 0;
}

int choose_turban_jump(Turban *enemy)
{
    EnemyTrigger *trigger = enemy_triggers;
    Vec3 *target;
    unsigned i;
    Vec3 *entry;
    Vec3 delta, direction;
#ifdef NONMATCHING
    target = 0;
#endif
    if (!trigger) {
        return 0;
    }
    for (; trigger->count; ++trigger) {
        if (njDistanceP2P(&enemy->owner->position, &trigger->position) <
            trigger->radius) {
            entry = trigger->entries;
            for (i = 0; i < trigger->count; ++i, ++entry) {
                delta = *entry;
                njSubVector(&delta, &enemy->owner->position);
                direction = enemy->direction;
                direction.y = delta.y = 0.0F;
                if (fabsf((float)angle_between_vectors(&delta, &direction)) <
                    OPPOSITE_ANGLE) {
                    target = entry;
                }
            }
            /* @bug when every entry's bearing is exactly opposite direction's,
             * nothing sets target, and the original copies destination from
             * that unset pointer. the port returns 0 instead */
#ifdef NONMATCHING
            if (!target) {
                return 0;
            }
#endif
            enemy->destination = *target;
            return 1;
        }
    }
    return 0;
}

void step_turban_jump(Turban *enemy)
{
    if (enemy->owner->flags & ENEMY_OBSTACLE) {
        enemy->position.x += enemy->normal.x * OBSTACLE_STEP;
        enemy->position.y += enemy->normal.y * OBSTACLE_STEP;
        enemy->position.z += enemy->normal.z * OBSTACLE_STEP;
        enemy->owner->speed = 0.0F;
    }
    enemy->position.x += enemy->direction.x * enemy->owner->speed;
    enemy->position.y += enemy->jump_speed;
    enemy->position.z += enemy->direction.z * enemy->owner->speed;
    enemy->jump_speed -= enemy->settings->gravity;
}

void aim_turban_at_player(Turban *enemy)
{
    Vec3 delta = enemy->owner->player->position;
    njSubVector(&delta, &enemy->owner->position);
    aim_toward_vector(&enemy->owner->rotation, &delta,
                      enemy->settings->turn_limit);
    angles_to_vector(&enemy->owner->rotation, &delta);
    enemy->direction = delta;
}
