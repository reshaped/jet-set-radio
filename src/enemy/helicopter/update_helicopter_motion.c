#include "enemy/helicopter/helicopter.h"
#include "motion/stack.h"
#include "task/stack.h"

#ifdef __MWERKS__
#pragma push
#pragma opt_common_subs off

DEFINE_MOTION_FRAME(layer_frame, Helicopter, layer_frame)
#endif

/* run step's callback, then bake the pose into baked. the pose is motion, or
 * its mix with blend, with layer and loop played over it.
 * HELICOPTER_DRAW_PARTS skips the bake. a departed or hidden helicopter
 * skips both */
void update_helicopter_motion(Helicopter *v)
{
    if (v->enemy->flags & (ENEMY_DEPARTED | ENEMY_HIDDEN)) {
        return;
    }
    /* step and last_step are unsigned chars, so the masks change no value.
     * they spell the zero-extension the original does */
    if ((v->step & 0xffU) != (v->last_step & 0xffU)) {
        v->started = 0;
        v->last_step = v->step & 0xffU;
        v->blend = 0;
        v->blend_frame = 0;
        v->frame = 0;
    }
    helicopter_motion_steps[v->step & 0xffU](&v->task);
    if (v->enemy->flags & HELICOPTER_DETAIL_ACTIVE) {
        update_helicopter_layer(v);
    }
    if (v->enemy->flags & HELICOPTER_DRAW_PARTS) {
        return;
    }
    if (v->blend) {
#ifdef __MWERKS__
        push_motion(v->blend);
        mix_call()(v->model, v->baked, 0, v->motion, v->frame, v->blend_frame,
                   v->mix);
        pop_motion();
#else
        bake_mix(v->model, v->baked, 0, v->motion, v->frame, v->blend,
                 v->blend_frame, v->mix);
#endif
    } else {
        copy_motion_frame(v->model, v->baked, 0, v->motion, (unsigned)v->frame);
    }
    if (v->layer) {
        Motion *pose = v->baked;
#ifdef __MWERKS__
        push_motion(v->layer);
        layer_call()(v->model, pose, 0, pose, 0, layer_frame(v));
        pop_motion();
#else
        bake_layers(v->model, pose, 0, pose, 0, v->layer, v->layer_frame);
#endif
    }
    {
        Motion *pose = v->baked;
#ifdef __MWERKS__
        int offset = MEMBER_OFFSET(Helicopter, loop_frame);
        push_motion(v->loop);
        layer_call()(v->model, pose, 0, pose, 0,
                     *(float *)((char *)v + offset));
        pop_argument();
#else
        bake_layers(v->model, pose, 0, pose, 0, v->loop, v->loop_frame);
#endif
    }
    advance_motion(v->motions[HELICOPTER_CLIP_LOOP], &v->loop_frame, 1,
                   MOTION_LOOP);
}

#ifdef __MWERKS__
#pragma pop
#endif
