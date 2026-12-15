#include "stages/benten/breakable.h"
#include "collision/motion_call.h"
#include "sound/effect_call.h"

#define HIT_SOUND 22

void update_stage3_breakable(Task *task)
{
    Stage3Breakable *prop = (Stage3Breakable *)task;

    switch (prop->state) {
    case BREAKABLE_INIT:
        prop->state = BREAKABLE_IDLE;
        break;
    case BREAKABLE_IDLE:
        if (prop->flags & PROP_LOOP) {
            prop->frame += 1;
            if (prop->frame >= prop->motion->frames + (-1.0F)) {
                prop->frame = 0;
            }
        }
        if (prop->hits && prop->hits->id == TASK_PLAYER) {
            PLAY_EFFECT(EFFECT_POSITIONAL, task, &prop->position,
                        BANK_STAGE_MIDI, HIT_SOUND);
            prop->state = BREAKABLE_HIT;
        }
        break;
    case BREAKABLE_HIT:
        if (!(prop->flags & PROP_STATIC)) {
            prop->frame += 1;
            if (prop->frame >= prop->motion->frames + (-1.0F)) {
                prop->state = BREAKABLE_REMOVE;
            }
        }
        break;
    case BREAKABLE_REMOVE:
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
