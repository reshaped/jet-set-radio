#pragma opt_common_subs off
#include "enemy/turban/turban.h"
#include "enemy/turban/transition.h"

void turban_motion_stop(Task *task)
{
    if (!TURBAN(task)->started) {
        save_transition_pose(TURBAN(task));
        TURBAN(task)->motion = turban_motions[TURBAN_CLIP_STOP];
        TURBAN(task)->frame = 0.0F;
        begin_transition(TURBAN(task));
        TURBAN(task)->owner->speed = 0.0F;
        ++TURBAN(task)->started;
    } else if (TURBAN(task)->transition <= 0.0F) {
        advance_motion(TURBAN(task)->motion, &TURBAN(task)->frame, 1.0F,
                       MOTION_LOOP);
    } else {
        fade_transition(TURBAN(task));
    }
}
