#include "enemy/rivals/scene_trio.h"
#include "motion/stack.h"

void animate_scene_enemy(Task *task)
{
    if (TRIO(task)->enemy->flags & (ENEMY_DEPARTED | ENEMY_HIDDEN)) {
        return;
    }

    if (TRIO(task)->animation != TRIO(task)->previous_animation) {
        TRIO(task)->started = 0;
        TRIO(task)->previous_animation = TRIO(task)->animation;
        TRIO(task)->blend = 0;
    }
    trio_motion_steps[TRIO(task)->animation](task);

    if (TRIO(task)->blend) {
#ifdef __MWERKS__
        push_motion(TRIO(task)->blend);
        mix_call()(TRIO(task)->model, TRIO(task)->pose, 0, TRIO(task)->motion,
                   TRIO(task)->frame, TRIO(task)->blend_frame,
                   TRIO(task)->weight);
        pop_motion();
#else
        bake_mix(TRIO(task)->model, TRIO(task)->pose, 0, TRIO(task)->motion,
                 TRIO(task)->frame, TRIO(task)->blend, TRIO(task)->blend_frame,
                 TRIO(task)->weight);
#endif
    } else {
        copy_motion_frame(TRIO(task)->model, TRIO(task)->pose, 0,
                          TRIO(task)->motion, (unsigned)TRIO(task)->frame);
    }
}
