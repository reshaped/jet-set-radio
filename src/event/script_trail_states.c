#include "event/script_trail.h"

void script_trail_start(ScriptTrail *trail)
{
    trail->ticks = 0;
    trail->state = SCRIPT_TRAIL_EXTEND;
    trail->timer = 0;
    trail->flags = 0;
    trail->last = 0;
    trail->first = 0;
    trail->speeds[0] = 1.5F;
    step_script_trail(trail);
}

void script_trail_extend(ScriptTrail *trail)
{
    if (trail->flags & TRAIL_RETRACTING) {
        trail->state = SCRIPT_TRAIL_RETRACT;
    }
    if (!(trail->flags & (TRAIL_HIT | TRAIL_BLOCKED)) &&
        trail->last < TRAIL_COUNT - 1) {
        ++trail->last;
    }
    step_script_trail(trail);
    if (trail->ticks++ >= trail->source->duration) {
        trail->state = SCRIPT_TRAIL_RETRACT;
        trail->flags |= TRAIL_RETRACTING;
    }
}

void script_trail_retract(ScriptTrail *trail)
{
    if (++trail->first >= --trail->last) {
        trail->state = SCRIPT_TRAIL_FINISH;
    }
    step_script_trail(trail);
}

void script_trail_finish(ScriptTrail *trail)
{
    trail->flags |= TRAIL_FINISHED;
}
