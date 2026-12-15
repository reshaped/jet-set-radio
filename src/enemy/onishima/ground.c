#pragma opt_common_subs off
#pragma opt_propagation off
#include "motion/aim.h"
#include "motion/enemy_view.h"
#include "ninja_memory.h"
#include "enemy/onishima/onishima.h"
#include "collision/contact.h"

void resolve_onishima_ground(Task *task)
{
    Hit *hit;
    SegmentHit *ground;
    Vec3 delta;
    EnemyTask *owner = ONISHIMA(task)->owner;

    if (!(owner->flags & ENEMY_AIRBORNE) && owner->speed == 0.0F &&
        owner->vertical_speed == 0.0F) {
        return;
    }

    hit = ONISHIMA(task)->hits;
    if (hit) {
        ground = hit->data;
        ONISHIMA(task)->next_position.x = ground->point.x;
        ONISHIMA(task)->next_position.z = ground->point.z;
        ONISHIMA(task)->owner->flags &= ~ENEMY_OBSTACLE;
        njMemCopy(&ONISHIMA(task)->normal, &ground->plane.normal, sizeof(Vec3));
        while (hit) {
            if (!enemy_ignores_hit_tag(hit->tag)) {
                break;
            }
            hit = hit->next;
            ONISHIMA(task)->owner->flags |= ENEMY_OBSTACLE;
        }
        if (hit) {
            /* @bug Onishima's height comes from ground even where a later hit
             * grounds him. ground is the first hit, and gives him his x and z
             * too. a later hit grounds him where enemy_ignores_hit_tag names
             * ground's tag */
            ONISHIMA(task)->next_position.y = ground->point.y;
            ONISHIMA(task)->owner->vertical_speed =
                ONISHIMA(task)->next_position.y -
                ONISHIMA(task)->owner->position.y;
            ONISHIMA(task)->owner->flags &= ~ENEMY_AIRBORNE;
        } else {
            ONISHIMA(task)->owner->flags |= ENEMY_AIRBORNE;
        }
    } else {
        owner->flags |= ENEMY_AIRBORNE;
    }

    delta.x =
        ONISHIMA(task)->next_position.x - ONISHIMA(task)->owner->position.x;
    delta.y =
        ONISHIMA(task)->next_position.y - ONISHIMA(task)->owner->position.y;
    delta.z =
        ONISHIMA(task)->next_position.z - ONISHIMA(task)->owner->position.z;
    aim_toward_vector(&ONISHIMA(task)->owner->rotation, &delta,
                      ONISHIMA(task)->movement->angle_limit);
    ONISHIMA(task)->owner->position = ONISHIMA(task)->next_position;
    if (ONISHIMA(task)->owner->flags & ENEMY_AIRBORNE) {
        ONISHIMA(task)->owner->vertical_speed -=
            ONISHIMA(task)->movement->speed_step;
        if (ONISHIMA(task)->owner->vertical_speed > 0.0F) {
            ONISHIMA(task)->owner->vertical_speed = 0.0F;
        }
        {
            EnemyTask *falling = ONISHIMA(task)->owner;
            float fall = -ONISHIMA(task)->movement->top_speed;
            if (falling->vertical_speed < fall) {
                ONISHIMA(task)->owner->vertical_speed = fall;
            }
        }
        ONISHIMA(task)->owner->rotation.x = 0;
    }
    if (ONISHIMA(task)->owner->flags & ENEMY_OBSTACLE) {
        ONISHIMA(task)->normal.y = 0.0F;
        njUnitVector(&ONISHIMA(task)->normal);
    }
}
