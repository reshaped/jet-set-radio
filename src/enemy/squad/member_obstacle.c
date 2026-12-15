#include "draw/matrix.h"
#include "motion/aim.h"
#include "motion/angles.h"
#include "motion/enemy_view.h"
#include "motion/math.h"
#include "motion/vector.h"
#include "enemy/squad/enemy_member.h"
#include "collision/contact.h"

int resolve_member_grab_obstacle(Task *task)
{
    Vec3 position, delta;
    Angles rotation;
    Hit *hit = MEMBER(task)->hits;
    SegmentHit *contact;
    float range, height;

    if (hit) {
        MEMBER(task)->hits = 0;
        njPushMatrixEx();
        njTranslateEx(&MEMBER(task)->point.position);
        rotate_y(MEMBER(task)->point.rotation.y);
        if (MEMBER(task)->grab_slot == 0) {
            transform_point(&MEMBER(task)->action_offsets[0], &position);
            range = MEMBER(task)->action_ranges[0];
        } else {
            transform_point(&MEMBER(task)->action_offsets[1], &position);
            range = MEMBER(task)->action_ranges[1];
        }
        njPopMatrixEx();
        if (hit->tag == 29 || hit->tag == 28) {
            return 1;
        }
        if (enemy_ignores_hit_tag(hit->tag)) {
            delta = position;
            contact = hit->data;
            njSubVector(&delta, &contact->point);
            njSubVector(&delta, &contact->plane.normal);
            delta.y = 0;
            aim_toward_vector(&rotation, &delta, ANGLE_HALF_TURN);
            MEMBER(task)->point.rotation.y = rotation.y;
        }
        while (hit) {
            if (!enemy_ignores_hit_tag(hit->tag)) {
                break;
            }
            hit = hit->next;
        }
    }
    if (hit) {
        contact = hit->data;
        height = contact->point.y - position.y;
        if (height < 0) {
            /* @bug the original returns no value here. hold_player_grab
             * reads R0, which still holds the 0 enemy_ignores_hit_tag
             * returned for this hit, so the port returns 0 */
#ifdef __MWERKS__
            return;
#else
            return 0;
#endif
        }
        MEMBER(task)->point.rotation.x = -game_angle(height, range);
    } else {
        MEMBER(task)->point.rotation.x =
            step_angle(MEMBER(task)->point.rotation.x, 0,
                       MEMBER(task)->group->movement->angle_step);
    }
    return 0;
}
