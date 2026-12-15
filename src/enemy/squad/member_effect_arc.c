#include "timing.h"
#include "enemy/squad/enemy_squads.h"
#include "collision/segment_call.h"
#include "enemy/squad/member_effect.h"
#include "collision/contact.h"

void member_effect_arc(Task *task)
{
    Vec3 start = EFFECT(task)->position;

    if (EFFECT(task)->hits) {
        EFFECT(task)->position =
            ((SegmentHit *)EFFECT(task)->hits->data)->point;
        EFFECT(task)->state = MEMBER_EFFECT_START;
    } else {
        EFFECT(task)->position.y += EFFECT(task)->vertical_speed;
        EFFECT(task)->vertical_speed -= MOTION_STEP;
        advance_member_effect(task);
        REGISTER_SEGMENT(EFFECT(task)->segment, LOCAL_POINT(start, 0),
                         &EFFECT(task)->position, &EFFECT(task)->hits, task->id,
                         3);
        if (EFFECT(task)->arc_ticks++ > 2.0F * GAME_TICKS_PER_SECOND) {
            EFFECT(task)->state = MEMBER_EFFECT_FINISH;
        }
    }
}
