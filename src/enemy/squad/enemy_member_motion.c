#include "player/player.h"
#include "runtime.h"
#include "motion/aim.h"
#include "motion/angles.h"
#include "motion/math.h"
#include "motion/vector.h"
#include "enemy/squad/enemy_member.h"

/* members push apart when their bodies are closer than this, in decimetres */
#define MEMBER_SPACING 4.0F

float move_airborne_member(Task *task)
{
    Vec3 direction;

    if (MEMBER(task)->point.flags & ENEMY_OBSTACLE) {
        MEMBER(task)->next_position.x += MEMBER(task)->normal.x * 3.0F;
        MEMBER(task)->next_position.y += MEMBER(task)->normal.y * 3.0F;
        MEMBER(task)->next_position.z += MEMBER(task)->normal.z * 3.0F;
        MEMBER(task)->point.speed = 0;
    }
    angles_to_vector(&MEMBER(task)->point.rotation, &direction);
    MEMBER(task)->next_position.x += direction.x * MEMBER(task)->point.speed;
    MEMBER(task)->next_position.y += MEMBER(task)->jump_speed;
    MEMBER(task)->next_position.z += direction.z * MEMBER(task)->point.speed;
    MEMBER(task)->jump_speed -= MEMBER(task)->group->movement->speed_step;
    if (MEMBER(task)->jump_speed < -MEMBER(task)->group->movement->top_speed) {
        MEMBER(task)->jump_speed = -MEMBER(task)->group->movement->top_speed;
    }
    return 0;
}

#pragma opt_common_subs off
void turn_enemy_member(Task *task)
{
    EnemyTask *enemy = (EnemyTask *)task->parent;
    Vec3 delta;
    Angles *angles = &MEMBER(task)->point.rotation;

    MEMBER(task)->previous_yaw = angles->y;
    if ((MEMBER(task)->point.flags & ENEMY_ATTACK_REQUEST) ||
        (enemy->flags & ENEMY_ATTACK_REQUEST)) {
        delta.x = enemy->player->position.x - MEMBER(task)->point.position.x;
        delta.y = enemy->player->position.y - MEMBER(task)->point.position.y;
        delta.z = enemy->player->position.z - MEMBER(task)->point.position.z;
        aim_toward_vector(angles, &delta,
                          MEMBER(task)->group->movement->angle_limit);
    } else {
        angles->x = step_angle(angles->x, enemy->rotation.x,
                               MEMBER(task)->group->movement->angle_limit);
        angles->y = step_angle(angles->y, enemy->rotation.y,
                               MEMBER(task)->group->movement->angle_limit);
    }
}

#pragma opt_common_subs on
int member_touches_player(Task *task)
{
    Hit *hit;
    hit = MEMBER(task)->collision_hits;
    while (hit) {
        if (hit->id != TASK_PLAYER) {
            hit = hit->next;
        } else {
            return 1;
        }
    }
    return 0;
}

void adjust_member_speed(Task *task, float speed)
{
    EnemyMember *m = MEMBER(task);
    EnemyMovement *movement = m->group->movement;
    float step = movement->acceleration;

    if (m->point.flags & ENEMY_STOP_REQUEST) {
        speed = movement->speed * 2.0F;
        step *= 4.0F;
    }
    if (m->point.speed < speed) {
        m->point.speed += step;
        if (m->point.speed > speed) {
            m->point.speed = speed;
        }
    } else if (m->point.speed > speed) {
        m->point.speed -= movement->deceleration;
    }
}

#pragma opt_common_subs off
void start_member_jump(Task *task)
{
    EnemyMovement *movement;
    Vec3 *position = &MEMBER(task)->next_position;
    Vec3 target = MEMBER(task)->point.aim;
    Vec3 delta;

    if (MEMBER(task)->group->enemy->flags & SQUAD_HEAD_ON) {
        target.x += rand() / RAND_RANGE * 40.0F + -20.0F;
        target.z += rand() / RAND_RANGE * 40.0F + -20.0F;
        delta.x = target.x - position->x;
        delta.y = 0;
        delta.z = target.z - position->z;
        MEMBER(task)->point.speed =
            game_sqrt(delta.x * delta.x + delta.z * delta.z) /
            MEMBER(task)->group->movement->interval;
        aim_toward_vector(&MEMBER(task)->point.rotation, &delta, 0x71c);
    } else {
        delta.x = target.x - position->x;
        delta.y = 0;
        delta.z = target.z - position->z;
        movement = MEMBER(task)->group->movement;
        MEMBER(task)->point.speed = movement->reach / movement->interval;
        aim_toward_vector(&MEMBER(task)->point.rotation, &delta, 0x2aaa);
    }
    movement = MEMBER(task)->group->movement;
    /* jump_speed loses speed_step a tick, so the jump lands about interval
     * ticks later */
    MEMBER(task)->jump_speed =
        movement->speed_step * movement->interval * 0.5F +
        MEMBER(task)->vertical_speed;
}

#pragma opt_common_subs on
void check_member_contact(Task *task)
{
    Hit *hit;

    if (MEMBER(task)->point.flags & ENEMY_PLAYER_CONTACT) {
        return;
    }
    for (hit = MEMBER(task)->body_hits; hit; hit = hit->next) {
        if (hit->id == TASK_PLAYER) {
            MEMBER(task)->point.flags |= ENEMY_PLAYER_CONTACT;
            return;
        }
    }
}

void separate_enemy_members(Task *task)
{
    Hit *hit;
    PairHit *pair;
    Vec3 delta;
    float depth;

    hit = MEMBER(task)->body_hits;
    while (hit) {
        /* 669 to 1180 are the IDs allocate_effect_id hands out. the member
         * keeps its spacing from any body whose task took one, not only from
         * other members */
        if (hit->id >= 669 && hit->id <= 1180) {
            pair = hit->data;
            delta = pair->position;
            njSubVector(&delta, &pair->other_position);
            if (delta.x != 0 || delta.z != 0) {
                depth = MEMBER_SPACING - njUnitVector(&delta);
                if (depth > 0) {
                    depth *= 0.5F;
                    MEMBER(task)->point.position.x += delta.x * depth;
                    MEMBER(task)->point.position.y += delta.y * depth;
                    MEMBER(task)->point.position.z += delta.z * depth;
                }
                break;
            }
        }
        hit = hit->next;
    }
}
