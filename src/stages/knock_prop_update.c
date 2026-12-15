#include "timing.h"
#include "stages/knock_prop.h"
#include "event/attract.h"
#include "collision/contact.h"
#include "sound/effect_call.h"

/* a hit throws the prop along the hitter's direction at THROW_SCALE times
 * the hitter's speed */
#define THROW_SCALE 1.2F

void update_knock_prop(KnockProp *prop)
{
    switch (prop->state) {
    case KNOCK_IDLE:
        if (prop->hits && prop->hits->id == TASK_PLAYER) {
            PairHit *pair = (PairHit *)prop->hits->data;
            float speed = pair->other_speed;
            prop->timer = 0;
            prop->velocity.x = speed * pair->other_direction.x * THROW_SCALE;
            prop->velocity.y = 0;
            prop->velocity.z = speed * pair->other_direction.z * THROW_SCALE;
            prop->spin.x = PROP_SPIN_X;
            prop->spin.y = PROP_SPIN_Y;
            prop->spin.z = PROP_SPIN_Z;
            if (!prop->sound && !attract_playback && prop->sound_id >= 0) {
                START_EFFECT(prop->sound, 0, &prop->task, &prop->position, 16,
                             prop->sound_id);
            }
            ++prop->state;
        }
        prepare_knock_prop(prop);
        break;
    case KNOCK_AIRBORNE:
        ++prop->timer;
        prop->velocity.y -= PROP_GRAVITY * MOTION_STEP;
        prop->position.x += prop->velocity.x;
        prop->position.y += prop->velocity.y;
        prop->position.z += prop->velocity.z;
        prop->rotation.x += prop->spin.x;
        prop->rotation.y += prop->spin.y;
        prop->rotation.z += prop->spin.z;
        if (prop->timer > GAME_TICKS_PER_SECOND) {
            prop->state = KNOCK_REMOVE;
        }
        prepare_knock_prop(prop);
        break;
    case KNOCK_REMOVE:
        delete_task(&prop->task);
        break;
    }
    if (prop->sound) {
        if (prop->sound->finished) {
            delete_task(&prop->sound->task);
            prop->sound = 0;
        } else {
            position_effect(prop->sound, &prop->position);
        }
    }
}
