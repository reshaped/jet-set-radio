#pragma opt_common_subs off
#include "enemy/turban/turban.h"
#include "enemy/turban/transition.h"

void turban_motion_run(Task *task)
{
    if (!TURBAN(task)->started) {
        save_transition_pose(TURBAN(task));
        TURBAN(task)->motion = turban_motions[TURBAN_CLIP_STRIDE];
        advance_motion(TURBAN(task)->motion, &TURBAN(task)->stride_frame, 1.0F,
                       MOTION_LOOP);
        TURBAN(task)->frame = TURBAN(task)->stride_frame;
        begin_transition(TURBAN(task));
        TURBAN(task)->stride_weight = 0.0F;
        ++TURBAN(task)->started;
        return;
    }
    if (TURBAN(task)->owner->speed == 0.0F &&
        TURBAN(task)->previous_yaw == TURBAN(task)->owner->rotation.y) {
        TURBAN(task)->animation = TURBAN_ANIM_IDLE;
        return;
    }
    if (TURBAN(task)->transition > 0.0F) {
        fade_transition(TURBAN(task));
        TURBAN(task)->stride_weight = 0.0F;
    } else {
        blend_turban_stride(TURBAN(task));
    }
}
