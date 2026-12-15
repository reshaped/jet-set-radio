#include "timing.h"
#include "runtime.h"
#include "stages/light_prop.h"
#include "object/area.h"
#include "collision/contact.h"
#include "sound/effect_call.h"
#include "event/attract.h"

/* a hit throws the prop along the hitter's direction at THROW_SCALE times
 * the hitter's speed. it rises at LIFT_SCALE times that speed. each spin
 * is a random amount below its axis's limit, in 1/65536 turns a thirtieth
 * of a second. the one bounce keeps REBOUND of the fall speed. it sets the
 * spins to BOUNCE_SPIN_X, BOUNCE_SPIN_Y and BOUNCE_SPIN_Z, in 1/65536 turns
 * a tick */
#define THROW_SCALE 0.6F
#define LIFT_SCALE 0.3F
#define SPIN_X_LIMIT 600.0F
#define SPIN_Y_LIMIT 800.0F
#define SPIN_Z_LIMIT 1000.0F
#define REBOUND 0.6F
#define BOUNCE_SPIN_X -200
#define BOUNCE_SPIN_Y 200
#define BOUNCE_SPIN_Z -300

void update_light_prop(LightProp *prop)
{
    Hit *hit;
    switch (prop->state) {
    case BOUNCE_IDLE:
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
            prop->velocity.z =
                speed * pair->other_direction.z * (THROW_SCALE * MOTION_STEP);
            prop->velocity.y = speed * (LIFT_SCALE * MOTION_STEP);
            prop->spin.x =
                (rand() / RAND_RANGE) * (SPIN_X_LIMIT * (float)MOTION_STEP);
            prop->spin.y =
                (rand() / RAND_RANGE) * (SPIN_Y_LIMIT * (float)MOTION_STEP);
            prop->spin.z =
                (rand() / RAND_RANGE) * (SPIN_Z_LIMIT * (float)MOTION_STEP);
            prop->object_state = 0;
            if (!prop->sound && !attract_playback && prop->sound_id >= 0) {
                START_EFFECT(prop->sound, 0, &prop->task, &prop->position, 16,
                             prop->sound_id);
            }
            prop->state = BOUNCE_AIRBORNE;
        }
        prepare_light_prop(prop);
        break;
    case BOUNCE_AIRBORNE:
        ++prop->timer;
        prop->velocity.y -= PROP_GRAVITY * MOTION_STEP;
        prop->position.x += prop->velocity.x;
        prop->position.y += prop->velocity.y;
        prop->position.z += prop->velocity.z;
        prop->rotation.x += prop->spin.x;
        prop->rotation.y += prop->spin.y;
        prop->rotation.z += prop->spin.z;
        if (prop->velocity.y < 0 && prop->contacts) {
            prop->velocity.y = -(prop->velocity.y * REBOUND);
            prop->spin.x = BOUNCE_SPIN_X;
            prop->spin.y = BOUNCE_SPIN_Y;
            prop->spin.z = BOUNCE_SPIN_Z;
            prop->state = BOUNCE_FALL;
        }
        if (prop->timer > GAME_TICKS_PER_SECOND) {
            prop->state = BOUNCE_REMOVE;
        }
        prepare_light_prop(prop);
        break;
    case BOUNCE_FALL:
        ++prop->timer;
        prop->velocity.y -= PROP_GRAVITY * MOTION_STEP;
        prop->position.x += prop->velocity.x;
        prop->position.y += prop->velocity.y;
        prop->position.z += prop->velocity.z;
        prop->rotation.x += prop->spin.x;
        prop->rotation.y += prop->spin.y;
        prop->rotation.z += prop->spin.z;
        if (prop->timer > GAME_TICKS_PER_SECOND) {
            prop->state = BOUNCE_REMOVE;
        }
        prepare_light_prop(prop);
        break;
    case BOUNCE_REMOVE:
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
