#include "enemy/beam/beam.h"
#include "motion/stack.h"

#ifdef __MWERKS__
#pragma push
#pragma opt_common_subs off
DEFINE_MOTION_FRAME(overlay_frame, BeamTask, overlay_frame)
#endif

void animate_beam_task(Task *task)
{
    if (BEAM(task)->owner->flags & (ENEMY_DEPARTED | ENEMY_HIDDEN)) {
        return;
    }
    if (BEAM(task)->animation != BEAM(task)->previous_animation) {
        BEAM(task)->started = 0;
        BEAM(task)->previous_animation = BEAM(task)->animation;
        /* the second store to overlay_motion repeats the first, with nothing
         * read between */
        BEAM(task)->overlay_motion = 0;
        BEAM(task)->blend_motion = 0;
        BEAM(task)->overlay_motion = 0;
    }
    enemy_beam_animations[BEAM(task)->animation](task);
    if (BEAM(task)->blend_motion) {
        /* both arms make one call. CodeWarrior's arm pushes blend_motion,
         * the one argument passed on the stack, by hand */
#ifdef __MWERKS__
        push_motion(BEAM(task)->blend_motion);
        mix_call()(BEAM(task)->model, BEAM(task)->pose, 0, BEAM(task)->motion,
                   BEAM(task)->frame, BEAM(task)->blend_frame,
                   BEAM(task)->blend);
        pop_motion();
#else
        bake_mix(BEAM(task)->model, BEAM(task)->pose, 0, BEAM(task)->motion,
                 BEAM(task)->frame, BEAM(task)->blend_motion,
                 BEAM(task)->blend_frame, BEAM(task)->blend);
#endif
    } else {
        copy_motion_frame(BEAM(task)->model, BEAM(task)->pose, 0,
                          BEAM(task)->motion, BEAM(task)->frame);
    }
    if (BEAM(task)->overlay_motion) {
        Motion *pose = BEAM(task)->pose;
        /* both arms make one call. CodeWarrior's arm pushes overlay_motion,
         * the one argument passed on the stack, by hand. it loads
         * overlay_frame by its offset, as DEFINE_MOTION_FRAME spells it */
#ifdef __MWERKS__
        push_motion(BEAM(task)->overlay_motion);
        layer_call()(BEAM(task)->model, pose, 0, pose, 0,
                     overlay_frame(BEAM(task)));
        pop_motion();
#else
        bake_layers(BEAM(task)->model, pose, 0, pose, 0,
                    BEAM(task)->overlay_motion, BEAM(task)->overlay_frame);
#endif
    }
}

#ifdef __MWERKS__
#pragma pop
#endif
