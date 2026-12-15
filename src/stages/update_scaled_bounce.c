#include "timing.h"
#include "stages/scaled_bounce.h"
#include "object/area.h"
#include "event/attract.h"
#include "sound/effect_call.h"

/* a hit throws the prop along the hitter's direction at THROW_SCALE times
 * the hitter's speed. it rises at LIFT_SCALE times that speed */
#define THROW_SCALE 1.2F
#define LIFT_SCALE 0.6F

void step_scaled_bounce(ScaledBounce *prop)
{
    Hit *hit;

    switch (prop->state) {
    case KNOCK_IDLE:
        if (prop->placement->flags & PLACEMENT_LINKED) {
            AreaTask *area = (AreaTask *)prop->placement->data.linked;
            if (area) {
                hit = area->hits;
            }
#ifndef __MWERKS__
            /* the original leaves hit unset for a null area, and the port
             * clears it. area is never null here, since the code sets
             * PLACEMENT_LINKED only beside a non-null data.linked */
            else {
                hit = 0;
            }
#endif
        } else {
            hit = prop->hits;
        }
        if (hit) {
            PairHit *pair = (PairHit *)hit->data;
            float speed = pair->other_speed;
            prop->timer = 0;
            prop->velocity.x =
                speed * pair->other_direction.x * (THROW_SCALE * MOTION_STEP);
            prop->velocity.y = speed * (LIFT_SCALE * MOTION_STEP);
            prop->velocity.z =
                speed * pair->other_direction.z * (THROW_SCALE * MOTION_STEP);
            prop->spin.x = (int)(PROP_SPIN_X * MOTION_STEP);
            prop->spin.y = (int)(PROP_SPIN_Y * MOTION_STEP);
            prop->spin.z = (int)(PROP_SPIN_Z * MOTION_STEP);
            if (!prop->sound && !attract_playback && prop->sound_id >= 0) {
                START_EFFECT(prop->sound, 0, &prop->task, &prop->position, 16,
                             prop->sound_id);
            }
            prop->state = KNOCK_AIRBORNE;
        }
        prepare_scaled_bounce(prop);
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
        prepare_scaled_bounce(prop);
        break;
    case KNOCK_REMOVE:
        delete_task(&prop->task);
        break;
    }
    if (prop->sound) {
        if (prop->sound->finished) {
            delete_task(&prop->sound->task);
            prop->sound = 0;
        } else if (prop->sound) {
            position_effect(prop->sound, &prop->position);
        }
    }
}
