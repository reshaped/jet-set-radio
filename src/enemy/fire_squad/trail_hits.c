#pragma opt_common_subs off
#include "timing.h"
#include "motion/vector.h"
#include "enemy/fire_squad/trail.h"
#include "collision/contact.h"
#include "collision/bodies.h"
#include "system/member_offset.h"

Task *create_pulse(Task *parent, Vec3 *position, int frames, int collides,
                   float max_scale);

void check_fire_squad_member_trail(FireSquadTrail *trail)
{
    Vec3 *point;
    char *cursor;
    Hit *hit;
    int i;
    float distance;

    trail->flags &= ~TRAIL_HIT;
    ++trail->pulse_ticks;
    for (i = trail->first; i < trail->last; ++i) {
        if (trail->hits[i]) {
            Hit *contact = trail->hits[i];
            PairHit *pair = contact->data;
            trail->last = i;
            trail->flags |= TRAIL_HIT;
            if (trail->pulse_ticks > GAME_TICKS_PER_SECOND &&
                contact->id != TASK_PLAYER) {
                int collides = 1;
                create_pulse(0, &pair->position, 10 * GAME_TICKS_PER_SECOND,
                             collides, 1.0F);
                trail->pulse_ticks = 0;
            }
            break;
        }
    }

    if (trail->timer < FIRE_TRAIL_SEGMENT_TICKS) {
        return;
    }
    trail->timer = 0;
    hit = trail->segment_hit;
    if (hit) {
        point = hit->data;
        trail->segment_hit = 0;
        trail->flags |= TRAIL_BLOCKED;
        distance = njDistanceP2P(trail->source->position, point);
        /* cursor + the offset of points is &trail->points[i] */
        for (i = trail->last, cursor = (char *)vec_at(trail, i);
             i > trail->first; cursor -= sizeof(Vec3), --i) {
            Vec3 *sample =
                (Vec3 *)(cursor + MEMBER_OFFSET(FireSquadTrail, points));
            if (njDistanceP2P(trail->source->position, sample) > distance) {
                --trail->last;
            } else {
                break;
            }
        }
        if (trail->pulse_ticks > GAME_TICKS_PER_SECOND &&
            hit->id != TASK_PLAYER) {
            int collides = 1;
            create_pulse(0, point, 10 * GAME_TICKS_PER_SECOND, collides, 1.0F);
            trail->pulse_ticks = 0;
        }
    } else {
        trail->flags &= ~TRAIL_BLOCKED;
    }
}
