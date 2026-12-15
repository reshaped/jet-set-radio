#include "motion/aim.h"
#include "motion/angles.h"
#include "motion/enemy_view.h"
#include "ninja_memory.h"
#include "enemy/squad/enemy_member.h"
#include "collision/contact.h"

#pragma opt_common_subs off
#pragma opt_propagation off
void resolve_member_ground(Task *task)
{
    Hit *hit;
    SegmentHit *floor;
    Vec3 delta;
    float limit, step, *vertical_speed;

    MEMBER(task)->previous = MEMBER(task)->point.position;
    if (MEMBER(task)->point.flags & (MEMBER_GRABBING | ENEMY_HIDDEN)) {
        return;
    }
    MEMBER(task)->point.flags &= ~ENEMY_OBSTACLE;
    if (MEMBER(task)->point.flags & MEMBER_ATTACHED) {
        resolve_member_probes(task);
        MEMBER(task)->point.position = MEMBER(task)->next_position;
        return;
    }
    if (!(MEMBER(task)->point.flags & ENEMY_AIRBORNE) &&
        MEMBER(task)->point.speed == 0 && MEMBER(task)->vertical_speed == 0) {
        MEMBER(task)->point.position = MEMBER(task)->next_position;
        MEMBER(task)->hits = 0;
        return;
    }

    hit = MEMBER(task)->hits;
    while (hit && hit->id == task->id) {
        hit = hit->next;
    }
    if (hit) {
        floor = hit->data;
        MEMBER(task)->next_position.x = floor->point.x;
        MEMBER(task)->next_position.z = floor->point.z;
        if (enemy_ignores_hit_tag(hit->tag)) {
            njMemCopy(&MEMBER(task)->normal, &floor->plane.normal,
                      sizeof(Vec3));
            MEMBER(task)->next_position.x += MEMBER(task)->normal.x;
            MEMBER(task)->next_position.y += MEMBER(task)->normal.y;
            MEMBER(task)->next_position.z += MEMBER(task)->normal.z;
        }
        while (hit) {
            if (!enemy_ignores_hit_tag(hit->tag)) {
                break;
            }
            hit = hit->next;
            MEMBER(task)->point.flags |= ENEMY_OBSTACLE;
        }
    }

    if (hit) {
        MEMBER(task)->next_position.y = ((SegmentHit *)hit->data)->point.y;
        delta.x =
            MEMBER(task)->next_position.x - MEMBER(task)->point.position.x;
        delta.y =
            MEMBER(task)->next_position.y - MEMBER(task)->point.position.y;
        delta.z =
            MEMBER(task)->next_position.z - MEMBER(task)->point.position.z;
        aim_toward_vector(&MEMBER(task)->point.rotation, &delta,
                          ANGLE_HALF_TURN);
        MEMBER(task)->vertical_speed =
            MEMBER(task)->next_position.y - MEMBER(task)->point.position.y;
        MEMBER(task)->point.flags &= ~ENEMY_AIRBORNE;
        /* the ground is an actor when it is the skater or a task with an ID
         * from allocate_effect_id. those IDs run from 669 to 1180 */
        if (hit->id == TASK_PLAYER || (hit->id >= 669 && hit->id <= 1180)) {
            MEMBER(task)->point.flags |= MEMBER_ON_ACTOR;
        } else {
            MEMBER(task)->point.flags &= ~MEMBER_ON_ACTOR;
        }
    } else {
        if (MEMBER(task)->vertical_speed > 0) {
            MEMBER(task)->vertical_speed = 0;
        }
        vertical_speed = &MEMBER(task)->vertical_speed;
        step = MEMBER(task)->group->movement->speed_step;
        *vertical_speed -= step;
        limit = -MEMBER(task)->group->movement->top_speed;
        if (MEMBER(task)->vertical_speed < limit) {
            MEMBER(task)->vertical_speed = limit;
        }
        MEMBER(task)->point.rotation.x = 0;
        MEMBER(task)->point.flags |= ENEMY_AIRBORNE;
    }
    MEMBER(task)->point.position = MEMBER(task)->next_position;
    MEMBER(task)->hits = 0;
}
