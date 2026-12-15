#include "stages/bantam/gate.h"
#include "stages/prop_return.h"
#include "collision/motion_call.h"
#include "stages/bantam/overrides.h"
#include "stages/prop_callbacks.h"

#define QUEUE_DISTANCE_SQ 10000.0F
#define COLLISION_DISTANCE_SQ 40000.0F

#define OPEN_GATE()                                                            \
    do {                                                                       \
        if (!attract_playback && !prop->effect)                                \
            prop->effect =                                                     \
                play_stage5_effect(task, prop->sound, &prop->position);        \
        prop->state = TRIGGER_PLAY;                                            \
    } while (0)

void update_stage5_gate(Task *task)
{
    Stage5Gate *prop = (Stage5Gate *)task;
    Vec3 axis, facing, scale;
    PairHit *pair;
    float distance;

    axis = stage5_gate_axis.axis;
    switch (prop->state) {
    case TRIGGER_START:
        prop->state = TRIGGER_IDLE;
        break;
    case TRIGGER_IDLE:
        if (prop->hits) {
            /* HIT_PAIR is a hit whose data is a PairHit */
            if (prop->hits->type == HIT_PAIR &&
                (pair = (PairHit *)prop->hits->data) != 0) {
                prop_facing(&axis, &prop->rotation, &facing);
                prop->scale.z = vector_dot(&pair->other_direction, &facing) > 0
                                    ? fabsf(prop->scale.z)
                                    : -fabsf(prop->scale.z);
            }
            OPEN_GATE();
        } else if (prop->front_hits) {
            prop->scale.z = -fabsf(prop->scale.z);
            OPEN_GATE();
        } else if (prop->back_hits) {
            prop->scale.z = fabsf(prop->scale.z);
            OPEN_GATE();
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
    if (prop->effect && prop->effect->finished) {
        delete_task(&prop->effect->task);
        prop->effect = 0;
    }
    njPushMatrixEx();
    njTranslateEx(&prop->position);
    njRotateEx(&prop->rotation, 0);
    distance = stage_reference_distance_sq(&prop->position);
    njPushMatrixEx();
    njScaleEx(&prop->scale);
    prop->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(prop->task.matrix));
    if (distance < QUEUE_DISTANCE_SQ) {
        queue_prop_draw(&prop->task, prop->textures, prop->model, prop->motion,
                        prop->frame);
    }
    njPopMatrixEx();
    if (distance < COLLISION_DISTANCE_SQ) {
        njPushMatrixEx();
        prop_collision_scale(&prop->scale, &scale);
        REGISTER_MOTION(body_track_call, prop->body, 0, 0, &prop->hits,
                        prop->task.id);
        REGISTER_MOTION(collision_track_call, prop->front, 0, 0,
                        &prop->front_hits, prop->task.id);
        REGISTER_MOTION(collision_track_call, prop->back, 0, 0,
                        &prop->back_hits, prop->task.id);
        njPopMatrixEx();
    }
    njPopMatrixEx();
}
