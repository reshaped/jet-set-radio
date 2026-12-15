#include "motion/enemy_view.h"
#include "ninja_memory.h"
#include "enemy/tank/group.h"
#include "collision/contact.h"

void read_tank_ground(TankGroup *group)
{
    EnemyTask *owner = group->owner;
    Vec3 prev;
    Hit *hit;
    SegmentHit *contact;

    if (owner->flags & ENEMY_WAIT_PATH) {
        return;
    }
    prev = owner->position;
    if (owner->speed == 0 && owner->vertical_speed == 0) {
        owner->position = group->position;
        return;
    }
    if ((hit = group->hits)) {
        if (hit) {
            contact = hit->data;
            group->position.x = contact->point.x;
            group->position.z = contact->point.z;
            owner->flags &= ~ENEMY_OBSTACLE;
            njMemCopy(&group->normal, &contact->plane.normal, sizeof(Vec3));
            while (hit) {
                if (!enemy_ignores_hit_tag(hit->tag)) {
                    break;
                }
                hit = hit->next;
                owner->flags |= ENEMY_OBSTACLE;
            }
        }
    }
    if (hit) {
        contact = hit->data;
        group->position.y = contact->point.y;
        owner->vertical_speed = group->position.y - prev.y;
        owner->flags &= ~ENEMY_AIRBORNE;
        njMemCopy(&group->normal, &contact->plane.normal, sizeof(Vec3));
    } else {
        if (group->owner->vertical_speed > 0.0F) {
            group->owner->vertical_speed = 0.0F;
        }
        group->normal.x = group->normal.z = 0.0F;
        group->normal.y = 1.0F;
        owner->vertical_speed -= group->movement->gravity;
        if (owner->vertical_speed < -group->movement->terminal_speed) {
            owner->vertical_speed = -group->movement->terminal_speed;
        }
        owner->flags |= ENEMY_AIRBORNE;
    }
    owner->position = group->position;
}
