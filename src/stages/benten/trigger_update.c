#include "stages/benten/trigger.h"
#include "stages/prop_return.h"
#include "collision/motion_call.h"
#include "sound/effect_call.h"

#define ACTIVE_DISTANCE_SQ 80000.0F

void update_stage3_swing(TriggerProp *prop)
{
    Vec3 axis, facing, scale;
    Vec3 *velocity;
    float distance;

    axis = stage3_swing_axis;
    switch (prop->state) {
    case TRIGGER_START:
        prop->state = TRIGGER_IDLE;
        break;
    case TRIGGER_IDLE:
        if (prop->hits) {
            velocity = get_stage_velocity();
            prop_facing(&axis, &prop->rotation, &facing);
            prop->scale.z = vector_dot(velocity, &facing) > 0
                                ? -fabsf(prop->scale.z)
                                : fabsf(prop->scale.z);
            if (!attract_playback) {
                PLAY_EFFECT(EFFECT_POSITIONAL, &prop->task, &prop->position,
                            BANK_SKATER, prop->sound);
            }
            prop->state = TRIGGER_PLAY;
        }
        break;
    case TRIGGER_PLAY:
        advance_prop(&prop->frame, &prop->motion, &prop->state, 1.0F, 1.0F);
        break;
    case TRIGGER_HOLD:
        check_prop_return(&prop->position, &prop->state);
        break;
    case TRIGGER_REVERSE:
        reverse_prop(&prop->frame, &prop->state);
        break;
    case TRIGGER_REMOVE:
        delete_task(&prop->task);
        break;
    }
    njPushMatrixEx();
    njTranslateEx(&prop->position);
    njRotateEx(&prop->rotation, 0);
    distance = stage_reference_distance_sq(&prop->position);
    njPushMatrixEx();
    njScaleEx(&prop->scale);
    prop->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(prop->task.matrix));
    if (distance < ACTIVE_DISTANCE_SQ) {
        queue_prop_draw(&prop->task, prop->textures, prop->model, prop->motion,
                        prop->frame);
    }
    njPopMatrixEx();
    if (distance < ACTIVE_DISTANCE_SQ) {
        njPushMatrixEx();
        prop_collision_scale(&prop->scale, &scale);
        REGISTER_MOTION(body_track_call, prop->body, 0, 0, &prop->hits,
                        prop->task.id);
        njPopMatrixEx();
    }
    njPopMatrixEx();
}
