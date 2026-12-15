#include "collision/motion_call.h"
#include "enemy/beam/beam.h"
#include "task/draw.h"

void update_beam_segment(Task *task)
{
    njPushMatrixEx();
    njUnitMatrix(0);
    enemy_beam_segment.a = BEAM(task)->origin;
    if (BEAM(task)->owner->flags & SNIPER_LOCKED) {
        enemy_beam_segment.b = *BEAM_SAMPLE(enemy_history_index);
    } else {
        enemy_beam_segment.b = *BEAM_SAMPLE(BEAM(task)->history_index);
    }
    REGISTER_MOTION(body_call, BEAM(task)->beam, 0, 0.0F,
                    &BEAM(task)->beam_hits, task->id);
    njPopMatrixEx();
}
