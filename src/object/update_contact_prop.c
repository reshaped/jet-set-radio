#include "collision/motion_call.h"
#include "sound/effect_call.h"
#include "stages/benten/trigger.h"
#include "event/attract.h"
#include "stages/draw.h"

/* the prop draws and registers its body only within this squared distance
 * of the stage's reference point */
#define ACTIVE_DISTANCE_SQ 80000.0F

void update_contact_prop(TriggerProp *prop)
{
    switch (prop->state) {
    case TRIGGER_START:
        prop->state = TRIGGER_IDLE;
        break;
    case TRIGGER_IDLE:
        if (prop->hits) {
            if (!attract_playback) {
                PLAY_EFFECT(EFFECT_POSITIONAL, &prop->task, &prop->position,
                            BANK_STAGE_SHOT, prop->sound);
            }
            prop->state = TRIGGER_PLAY;
        }
        break;
    case TRIGGER_PLAY: {
        float last;
        /* a frame a tick, not MOTION_STEP, so the motion runs slower in
         * PAL50 */
        ++prop->frame;
        last = prop->motion->frames + (-1.0F);
        if (last <= prop->frame) {
            prop->frame = last;
            prop->state = TRIGGER_HOLD;
        }
        break;
    }
    case TRIGGER_HOLD:
        break;
    case CONTACT_PROP_REMOVE:
        delete_task(&prop->task);
        break;
    }
    njPushMatrixEx();
    njTranslateEx(&prop->position);
    njRotateEx(&prop->rotation, 0);
    njScaleEx(&prop->scale);
    prop->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(prop->task.matrix));
    if (stage_reference_distance_sq(&prop->position) < ACTIVE_DISTANCE_SQ) {
        queue_prop_draw(&prop->task, prop->textures, prop->model, prop->motion,
                        prop->frame);
        REGISTER_MOTION(body_track_call, prop->body, 0, 0, &prop->hits,
                        prop->task.id);
    }
    njPopMatrixEx();
}
