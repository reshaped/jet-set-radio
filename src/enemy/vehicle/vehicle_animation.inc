/* the including source defines ActiveVehicle, TURN_ANGLE, VEHICLE_STATES
 * and VEHICLE_STATE_COUNT, and names this function UPDATE_VEHICLE */
#include "motion/stack.h"

#ifdef __MWERKS__
#pragma push
#pragma opt_common_subs off

DEFINE_MOTION_FRAME(layer_frame, ActiveVehicle, layer_frame)
#endif

void UPDATE_VEHICLE(ActiveVehicle *v)
{
#ifdef NONMATCHING
    if (v->state >= VEHICLE_STATE_COUNT || !VEHICLE_STATES[v->state]) {
        return;
    }
#endif
    if (v->driver->enemy->flags & (ENEMY_HIDDEN | ENEMY_DEPARTED)) {
        return;
    }

    if (v->sound) {
        if (v->sound->finished) {
            delete_task(&v->sound->task);
            v->sound = 0;
        } else {
            position_effect(v->sound, &v->driver->enemy->position);
        }
    }
    if (v->turn_sound) {
        if (v->turn_sound->finished) {
            delete_task(&v->turn_sound->task);
            v->turn_sound = 0;
        } else {
            position_effect(v->turn_sound, &v->driver->enemy->position);
        }
    }

    if (v->state != v->last_state) {
        v->started = 0;
        /* this call keeps only last_frame, not the angle TURN_ANGLE returns */
        TURN_ANGLE(v, &v->last_frame);
        v->last_state = v->state;
        v->part_motion = 0;
        v->part_frame = 0;
    }
    VEHICLE_STATES[v->state](v);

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
#ifdef __MWERKS__
        Motion *baked = v->baked;
        push_motion(v->layer);
        layer_call()(v->model, baked, 0, baked, 0, layer_frame(v));
        pop_motion();
#else
        bake_layers(v->model, v->baked, 0, v->baked, 0, v->layer,
                    v->layer_frame);
#endif
    }
}

#ifdef __MWERKS__
#pragma pop
#endif
