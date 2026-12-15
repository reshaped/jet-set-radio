#pragma opt_common_subs off
#include "enemy/turban/turban.h"
#include "enemy/turban/transition.h"

void turban_motion_idle(Task *task)
{
    float dx, dz;
    if (!TURBAN(task)->started) {
        save_transition_pose(TURBAN(task));
        TURBAN(task)->motion = turban_motions[TURBAN_CLIP_IDLE];
        TURBAN(task)->frame = 0.0F;
        begin_transition(TURBAN(task));
        ++TURBAN(task)->started;
        return;
    }
    if (TURBAN(task)->transition <= 0.0F) {
        TURBAN(task)->blend = 0;
        advance_motion(TURBAN(task)->motion, &TURBAN(task)->frame, 1.0F,
                       MOTION_LOOP);
    } else {
        fade_transition(TURBAN(task));
    }
    dx = TURBAN(task)->owner->position.x - TURBAN(task)->previous_position.x;
    dz = TURBAN(task)->owner->position.z - TURBAN(task)->previous_position.z;
    /* dx * dz is 0 for a move along x alone or z alone. only the yaw test can
     * start the run on such a move */
    if (dx * dz != 0.0F ||
        TURBAN(task)->previous_yaw != TURBAN(task)->owner->rotation.y) {
        TURBAN(task)->animation = TURBAN_ANIM_RUN;
    }
}
