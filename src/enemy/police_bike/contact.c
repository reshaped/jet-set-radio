#include "timing.h"
#include "motion/aim.h"
#include "motion/enemy_view.h"
#include "ninja_memory.h"
#include "enemy/police_bike/police_bike.h"
#include "collision/contact.h"

#define DRIVER(task) ((VehicleDriver *)(task))

#pragma opt_common_subs off

void before_driver_police_bike(Task *task)
{
    EnemyTask *enemy = DRIVER(task)->enemy;
    PoliceBike *v = (PoliceBike *)DRIVER(task)->vehicle;
    Vec3 delta, prev = enemy->position;
    Hit *hit;
    SegmentHit *contact;
    int grounded = 0;

    if (!(enemy->flags & ENEMY_AIRBORNE) && enemy->speed == 0 &&
        enemy->vertical_speed == 0) {
        return;
    }

    if ((hit = v->contacts[0].hits)) {
        contact = hit->data;
        enemy->position.x = contact->point.x;
        enemy->position.z = contact->point.z;
        enemy->flags &= ~ENEMY_OBSTACLE;
        njMemCopy(&DRIVER(task)->normal, &contact->plane.normal, sizeof(Vec3));
        while (hit) {
            if (!enemy_ignores_hit_tag(hit->tag)) {
                break;
            }
            hit = hit->next;
            enemy->flags |= ENEMY_OBSTACLE;
        }
        if (hit) {
            /* @bug the bike's height and normal come from contact even where a
             * later hit grounds the bike. contact is the first hit, and gives
             * the bike its x and z too. a later hit grounds the bike where
             * enemy_ignores_hit_tag names contact's tag */
            enemy->position.y = contact->point.y;
            enemy->vertical_speed = enemy->position.y - prev.y;
            enemy->flags &= ~ENEMY_AIRBORNE;
            DRIVER(task)->airborne_ticks = 0;
            njMemCopy(&DRIVER(task)->normal, &contact->plane.normal,
                      sizeof(Vec3));
            grounded = 1;
        }
    }
    if (!grounded) {
        enemy->vertical_speed =
            DRIVER(task)->next_position.y - enemy->position.y;
        enemy->vertical_speed -= police_bike_drive.gravity;
        if (enemy->vertical_speed > VEHICLE_MAX_RISE) {
            enemy->vertical_speed = VEHICLE_MAX_RISE;
        }
        enemy->position = DRIVER(task)->next_position;
        enemy->flags |= ENEMY_AIRBORNE;
        ++DRIVER(task)->airborne_ticks;
    }
    if (v->hits) {
        respond_to_hit_police_bike(v);
    } else {
        delta.x = enemy->position.x - prev.x;
        delta.y = enemy->position.y - prev.y;
        delta.z = enemy->position.z - prev.z;
        aim_toward_vector(&enemy->rotation, &delta, police_bike_drive.max_turn);
    }
}
