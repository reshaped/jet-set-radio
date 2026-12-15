#pragma opt_common_subs off
#include "enemy/turban/turban.h"

void turban_motion_slow(Task *task)
{
    if (!TURBAN(task)->started) {
        TURBAN(task)->motion = turban_motions[TURBAN_CLIP_SLOW];
        ++TURBAN(task)->started;
    }
    if (TURBAN(task)->owner->position.x == TURBAN(task)->previous_position.x &&
        TURBAN(task)->owner->position.z == TURBAN(task)->previous_position.z) {
        TURBAN(task)->animation = TURBAN_ANIM_STOP;
    } else {
        advance_motion(TURBAN(task)->motion, &TURBAN(task)->stride_frame, 1.0F,
                       MOTION_LOOP);
        TURBAN(task)->frame = TURBAN(task)->stride_frame;
    }
}
