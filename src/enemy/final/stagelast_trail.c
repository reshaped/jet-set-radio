#include "enemy/final/stagelast_trail.h"

void start_trail(Trail *trail)
{
    trail->ticks = 0;
    trail->state = TRAIL_EXTEND;
    trail->timer = 0;
    trail->flags = 0;
    trail->last = 0;
    trail->first = 0;
    trail->speeds[0] = 1.5F;
    update_trail_segments(trail);
    register_trail_bodies(trail);
}

/* common subexpressions are off for extend_trail. CodeWarrior then loads
 * the offset of trail->sound again after delete_task, as the original
 * does */
#pragma opt_common_subs off
void extend_trail(Trail *trail)
{
    if (trail->flags & TRAIL_RETRACTING) {
        trail->state = TRAIL_RETRACT;
    }
    check_trail_hits(trail);
    if (!(trail->flags & (TRAIL_HIT | TRAIL_BLOCKED)) &&
        trail->last < TRAIL_COUNT - 1) {
        ++trail->last;
    }
    update_trail_segments(trail);
    if (trail->ticks++ >= trail->source->duration) {
        trail->state = TRAIL_RETRACT;
        trail->flags |= TRAIL_RETRACTING;
        if (trail->sound) {
            delete_task(&trail->sound->task);
            trail->sound = 0;
        }
    }
    register_trail_bodies(trail);
}

#pragma opt_common_subs on

void retract_trail(Trail *trail)
{
    if (++trail->first >= --trail->last) {
        trail->state = TRAIL_FINISH;
    }
    update_trail_segments(trail);
}

void finish_trail(Trail *trail)
{
    trail->flags |= TRAIL_FINISHED;
    delete_task(&trail->task);
}
