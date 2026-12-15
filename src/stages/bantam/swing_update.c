#include "timing.h"
#include "stages/bantam/swing.h"
#include "stages/prop_direction.h"
#include "collision/motion_call.h"
#include "stages/bantam/overrides.h"
#include "stages/prop_callbacks.h"

void update_stage5_swing(Task *task)
{
    Stage5Swing *prop = (Stage5Swing *)task;
    Vec3 axis, facing;
    Vec3 *velocity;

    axis = stage5_swing_update_axis.axis;
    switch (prop->state) {
    case TRIGGER_START:
        prop->state = TRIGGER_IDLE;
        break;
    case TRIGGER_IDLE:
        if (prop->hits && prop->hits->id == TASK_PLAYER) {
            velocity = get_stage_velocity();
            prop_facing(&axis, &prop->rotation, &facing);
            prop->scale.z = vector_dot(velocity, &facing) > 0
                                ? -fabsf(prop->scale.z)
                                : fabsf(prop->scale.z);
            if (!attract_playback) {
                play_stage5_effect(task, prop->sound, &prop->position);
            }
            prop->state = TRIGGER_PLAY;
        }
        break;
    case TRIGGER_PLAY:
        advance_prop(&prop->frame, &prop->motion, &prop->state, 1.0F,
                     MOTION_STEP);
        break;
    case SWING_FADE:
        prop->color.alpha -= 1.0F / GAME_TICKS_PER_SECOND;
        if (prop->color.alpha < -1.0F) {
            prop->color.alpha = -1.0F;
            prop->state = SWING_REMOVE;
        }
        break;
    case SWING_REMOVE:
        delete_task(task);
        break;
    }
    njPushMatrixEx();
    njTranslateEx(&prop->position);
    njRotateEx(&prop->rotation, 0);
    njScaleEx(&prop->scale);
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
    if (stage_reference_distance_sq(&prop->position) < PROP_DRAW_DISTANCE_SQ) {
        queue_prop_draw(task, prop->textures, prop->model, prop->motion,
                        prop->frame);
        REGISTER_MOTION(body_track_call, prop->body, 0, 0, &prop->hits,
                        task->id);
    }
    njPopMatrixEx();
}
