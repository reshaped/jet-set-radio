#include "timing.h"
#include "sound/ambient_sound.h"
#include "stages/draw.h"
#include "collision/motion_call.h"
#include "stages/blinking_prop.h"
#include "event/attract.h"

/* the flash hides the prop for this many ticks of each quarter second */
#define HIDDEN_TICKS 3

void update_blinking_prop(Task *task)
{
    BlinkingProp *prop = (BlinkingProp *)task;
    float last;

    switch (prop->state) {
    case BLINK_INIT:
        prop->state = BLINK_WAIT_FOR_HIT;
        break;
    case BLINK_WAIT_FOR_HIT:
        if (prop->hits && prop->hits->id == TASK_PLAYER) {
            if (!attract_playback) {
                play_object_sound(task, prop->sound_id, &prop->position);
            }
            prop->state = BLINK_PLAY;
        }
        break;
    case BLINK_PLAY:
        prop->frame += 1;
        last = prop->motion->frames + (-1.0F);
        if (prop->frame >= last) {
            prop->frame = last;
            prop->state = BLINK_HOLD;
        }
        break;
    case BLINK_HOLD:
        prop->timer += 1;
        if (prop->timer >= 3 * GAME_TICKS_PER_SECOND) {
            prop->timer = 0;
            prop->state = BLINK_FLASH;
        }
        break;
    case BLINK_FLASH:
        prop->timer += 1;
        if ((int)prop->timer % (GAME_TICKS_PER_SECOND / 4) < HIDDEN_TICKS) {
            prop->flags |= BLINK_HIDDEN;
        } else {
            prop->flags &= ~BLINK_HIDDEN;
        }
        if (prop->timer > 2 * GAME_TICKS_PER_SECOND) {
            prop->flags &= ~BLINK_HIDDEN;
            prop->state = BLINK_DELETE;
        }
        break;
    case BLINK_DELETE:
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
