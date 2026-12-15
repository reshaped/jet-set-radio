#include "timing.h"
#include "collision/motion_call.h"
#include "sound/effect_call.h"
#include "stages/benten/trigger.h"
#include "player/player.h"
#include "event/attract.h"
#include "stages/draw.h"

/* the motion plays forward when the skater comes within this squared
 * distance. once it has played, it plays back when the skater is farther */
#define TRIGGER_DISTANCE_SQ 100
/* the prop draws and registers its body only within this squared distance
 * of the stage's reference point */
#define ACTIVE_DISTANCE_SQ 2500

void update_proximity_prop(TriggerProp *prop)
{
    Player *player;
    float dx, dy, dz;

    switch (prop->state) {
    case TRIGGER_START:
        prop->state = TRIGGER_IDLE;
        break;
    case TRIGGER_IDLE:
        player = (Player *)find_task(TASK_PLAYER);
        if (player) {
            dz = player->position.z - prop->position.z;
            dx = player->position.x - prop->position.x;
            dy = player->position.y - prop->position.y;
            if (dx * dx + dy * dy + dz * dz < TRIGGER_DISTANCE_SQ) {
                if (!attract_playback) {
                    PLAY_EFFECT(EFFECT_POSITIONAL, &prop->task, &prop->position,
                                BANK_STAGE_SHOT, prop->sound);
                }
                prop->state = TRIGGER_PLAY;
            }
        }
        break;
    case TRIGGER_PLAY: {
        float last;
        prop->frame += MOTION_STEP;
        last = prop->motion->frames + (-1.0F);
        if (last <= prop->frame) {
            prop->frame = last;
            prop->state = TRIGGER_HOLD;
        }
        break;
    }
    case TRIGGER_HOLD:
        player = (Player *)find_task(TASK_PLAYER);
        if (player) {
            dz = player->position.z - prop->position.z;
            dx = player->position.x - prop->position.x;
            dy = player->position.y - prop->position.y;
            if (dx * dx + dy * dy + dz * dz > TRIGGER_DISTANCE_SQ) {
                prop->state = TRIGGER_REVERSE;
            }
        }
        break;
    case TRIGGER_REVERSE:
        prop->frame -= MOTION_STEP;
        if (prop->frame <= 0) {
            prop->frame = 0;
            prop->state = TRIGGER_IDLE;
        }
        break;
    case TRIGGER_REMOVE:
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
