#include "enemy/vehicle/enemy_vehicle_init.h"
#include "motion/angles.h"
#include "motion/add.h"

/* the chance each tick that an idle member starts VEHICLE_CLIP_IDLE_TURN */
#define IDLE_TURN_CHANCE 0.01F

#pragma opt_propagation off
#include "enemy/enemy_pitch.h"

/* a bank without the tilt clip holds null or -1 at VEHICLE_CLIP_TILT */
void tilt_vehicle(Task *task)
{
    Vehicle *v = VEHICLE(task);
    Motion *motion = v->motions[VEHICLE_CLIP_TILT];
    int angle = v->point.rotation.x;
    float frame;
    if (!motion || motion == UNUSED_MOTION) {
        return;
    }
    if (!angle) {
        return;
    }
    frame = enemy_pitch_frame(angle);
    bake_additive(v->model, v->base, 0, v->base, 0.0F, motion, frame);
}

#pragma opt_propagation reset

#pragma opt_common_subs off
void vehicle_motion_idle(Task *task)
{
    if (!VEHICLE(task)->started) {
        start_vehicle_motion(VEHICLE(task), VEHICLE_CLIP_IDLE);
    } else {
        advance_motion(VEHICLE(task)->motion, &VEHICLE(task)->frame, 1,
                       MOTION_LOOP);
        if (!VEHICLE(task)->turn) {
            if (rand() / RAND_RANGE < IDLE_TURN_CHANCE) {
                VEHICLE(task)->turn =
                    VEHICLE(task)->motions[VEHICLE_CLIP_IDLE_TURN];
            }
        } else if (advance_motion(VEHICLE(task)->turn,
                                  &VEHICLE(task)->turn_frame, 1,
                                  MOTION_CLAMP)) {
            VEHICLE(task)->turn = 0;
            VEHICLE(task)->turn_frame = 0.0F;
        }
    }
}

void destroy_vehicle(Task *task)
{
    Vehicle *v = VEHICLE(task);
    syFree(v->base);
    syFree(v->blend);
    free_body(v->body);
    free_effect_id(task->id);
}
