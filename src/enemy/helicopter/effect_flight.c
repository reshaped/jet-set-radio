#include "timing.h"
#include "collision/segment_call.h"
#include "enemy/helicopter/effect.h"
#include "collision/contact.h"

#ifdef __MWERKS__
#pragma opt_common_subs off
#endif
void helicopter_effect_flight(Task *task)
{
    HelicopterEffect *e = (HelicopterEffect *)task;
    Vec3 last;

    advance_motion(e->motion, &e->frame, 1, MOTION_LOOP);
    e->scroll -= HELICOPTER_TRAIL_U_STEP;
    if (e->scroll < 0) {
        e->scroll += 1;
    }
    last = e->position;
    if (e->hits) {
        e->position = ((SegmentHit *)e->hits->data)->point;
        e->state = HELICOPTER_EFFECT_IMPACT;
    } else if (e->body_hits) {
        e->state = HELICOPTER_EFFECT_IMPACT;
    } else {
        steer_helicopter_effect(e);
        REGISTER_SEGMENT(e->segment, LOCAL_POINT(last, 0), &e->position,
                         &e->hits, task->id, 3);
        if (e->timer++ > 10 * GAME_TICKS_PER_SECOND) {
            delete_task(task);
        }
    }
}
