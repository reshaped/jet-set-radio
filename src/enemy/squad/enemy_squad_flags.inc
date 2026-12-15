#include "collision/contact.h"

#include "ninja_memory.h"
#include "motion/aim.h"
#include "motion/enemy_view.h"

/* move a squad or guard to next_position, corrected by the hits of the
 * segment REGISTER_GROUND_SEGMENT registered last tick. the first hit gives x
 * and z. the first hit that enemy_ignores_hit_tag doesn't ignore is the ground,
 * and gives y. a grounded enemy turns toward its horizontal step by at most
 * movement->angle_limit. with no ground, the enemy falls speed_step faster a
 * tick, up to top_speed. its pitch goes to 0, and it takes ENEMY_AIRBORNE. an
 * enemy with neither speed nor vertical speed stays put */
void RESOLVE_GROUND(Task *task)
{
    Hit *hit;
    SegmentHit *contact;
    Vec3 delta;
    int ignored_mask;

    if (SQUAD(task)->enemy->speed == 0.0F &&
        SQUAD(task)->enemy->vertical_speed == 0.0F) {
        goto stopped;
    }

    if ((hit = SQUAD(task)->hits)) {
        contact = hit->data;
        SQUAD(task)->next_position.x = contact->point.x;
        SQUAD(task)->next_position.z = contact->point.z;
        SQUAD(task)->enemy->flags &= ~ENEMY_OBSTACLE;
        /* an ignored first hit pushes next_position out along its normal,
         * which SQUAD(task)->normal keeps */
        if (enemy_ignores_hit_tag(hit->tag)) {
            njMemCopy(&SQUAD(task)->normal, &contact->plane.normal,
                      sizeof(Vec3));
            SQUAD(task)->next_position.x += SQUAD(task)->normal.x;
            SQUAD(task)->next_position.y += SQUAD(task)->normal.y;
            SQUAD(task)->next_position.z += SQUAD(task)->normal.z;
        }

        /* each hit skipped on the way to the ground sets ENEMY_OBSTACLE */
        goto begin_scan;
    next_hit:
        if (!enemy_ignores_hit_tag(hit->tag)) {
            goto resolve;
        }
        hit = hit->next;
        SQUAD(task)->enemy->flags |= ignored_mask;
    check_hit:
        if (hit) {
            goto next_hit;
        }
    }

resolve:
    if (hit) {
        contact = hit->data;
        SQUAD(task)->next_position.y = contact->point.y;
        delta.x = SQUAD(task)->next_position.x - SQUAD(task)->enemy->position.x;
        delta.y = 0.0F;
        delta.z = SQUAD(task)->next_position.z - SQUAD(task)->enemy->position.z;
        SQUAD(task)->enemy->vertical_speed =
            SQUAD(task)->next_position.y - SQUAD(task)->enemy->position.y;
        aim_toward_vector(&SQUAD(task)->enemy->rotation, &delta,
                          SQUAD(task)->movement->angle_limit);
        SQUAD(task)->enemy->flags &= ~ENEMY_AIRBORNE;
    } else {
        if (SQUAD(task)->enemy->vertical_speed > 0.0F) {
            SQUAD(task)->enemy->vertical_speed = 0.0F;
        }
        SQUAD(task)->enemy->vertical_speed -= SQUAD(task)->movement->speed_step;
        if (SQUAD(task)->enemy->vertical_speed <
            -SQUAD(task)->movement->top_speed) {
            SQUAD(task)->enemy->vertical_speed =
                -SQUAD(task)->movement->top_speed;
        }
        SQUAD(task)->enemy->rotation.x = 0;
        SQUAD(task)->enemy->flags |= ENEMY_AIRBORNE;
    }

    SQUAD(task)->enemy->position = SQUAD(task)->next_position;
    goto finish;

stopped:
    /* a stopped squad levels its pitch, and a stopped guard keeps it */
    if (LEVEL_WHEN_STOPPED) {
        SQUAD(task)->enemy->rotation.x = 0;
    }
finish:
    return;

begin_scan:
    ignored_mask = ENEMY_OBSTACLE;
    goto check_hit;
}
