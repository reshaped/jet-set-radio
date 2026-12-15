#include "timing.h"
#include "runtime.h"
#include "stages/flying_prop.h"
#include "event/attract.h"
#include "sound/effect_call.h"

void update_flying_prop(Task *task)
{
    FlyingProp *prop = (FlyingProp *)task;
    switch (prop->state) {
    case FLYING_PROP_IDLE:
        if (prop->hits) {
            if (prop->hits->id == TASK_PLAYER) {
                PairHit *pair = (PairHit *)prop->hits->data;
                float speed = pair->other_speed;
                prop->timer = 0;
                prop->velocity.x = speed * pair->other_direction.x * 1.2F;
                prop->velocity.z = speed * pair->other_direction.z * 1.2F;
                prop->velocity.y = speed * 0.6F;
                prop->spin.x = (rand() / RAND_RANGE) * 600.0F;
                prop->spin.y = (rand() / RAND_RANGE) * 800.0F;
                prop->spin.z = (rand() / RAND_RANGE) * 1000.0F;
                if (!attract_playback) {
                    PLAY_EFFECT(EFFECT_POSITIONAL, task, &prop->position,
                                BANK_STAGE_SHOT, prop->sound_id);
                }
            }
            prop->state = FLYING_PROP_FLY;
        }
        break;
    case FLYING_PROP_FLY:
        ++prop->timer;
        prop->velocity.y -= PROP_GRAVITY * MOTION_STEP;
        prop->position.x += prop->velocity.x;
        prop->position.y += prop->velocity.y;
        prop->position.z += prop->velocity.z;
        prop->rotation.x += prop->spin.x;
        prop->rotation.y += prop->spin.y;
        prop->rotation.z += prop->spin.z;
        ++prop->timer;
        /* the timer counts twice a tick, so the flight lasts 1.5 seconds */
        if (prop->timer >= 3 * GAME_TICKS_PER_SECOND) {
            delete_task(task);
        }
        break;
    }
    advance_effect_motion(&prop->effect);
    prop->frame += MOTION_STEP;
    if (prop->frame >= prop->motion->frames + (-1.0F)) {
        prop->frame = 0;
    }
    prepare_flying_prop(prop);
}
