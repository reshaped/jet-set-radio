#include "motion/vector.h"
#include "enemy/final/stagelast_trail.h"
#include "collision/contact.h"
#include "system/member_offset.h"

void check_trail_hits(Trail *trail)
{
    int i;
    char *cursor;
    float distance;
    SegmentHit *hit;

    trail->flags &= ~TRAIL_HIT;
    for (i = trail->first; i < trail->last; ++i) {
        if (trail->hits[i]) {
            trail->last = i;
            trail->flags |= TRAIL_HIT;
            break;
        }
    }

    if (trail->timer < TRAIL_SEGMENT_TICKS) {
        return;
    }
    trail->timer = 0;
    if (trail->segment_hit) {
        hit = trail->segment_hit->data;
        trail->segment_hit = 0;
        trail->flags |= TRAIL_BLOCKED;
        distance = njDistanceP2P(trail->source->position, &hit->point);
        /* cursor + MEMBER_OFFSET(Trail, points) is &trail->points[i] */
        for (i = trail->last, cursor = (char *)vec_at(trail, i);
             i > trail->first; cursor -= sizeof(Vec3), --i) {
            Vec3 *point = (Vec3 *)(cursor + MEMBER_OFFSET(Trail, points));
            if (njDistanceP2P(trail->source->position, point) > distance) {
                --trail->last;
            } else {
                break;
            }
        }
    } else {
        trail->flags &= ~TRAIL_BLOCKED;
    }
}
