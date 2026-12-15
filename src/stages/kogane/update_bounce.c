#include "timing.h"
#include "runtime.h"
#include "system/member_offset.h"
#include "sound/effect_call.h"
#include "stages/kogane/bounce.h"
#include "object/area.h"
#include "event/attract.h"

/* a falling prop that touches something rebounds upward at REBOUND times
 * its speed */
#define REBOUND 0.6F

void update_stage2_bounce(Stage2Bounce *prop)
{
    Hit *hit;
    switch (prop->state) {
    case BOUNCE_IDLE:
        if (prop->placement->flags & PLACEMENT_LINKED) {
            AreaTask *area = (AreaTask *)prop->placement->data.linked;
            /* spawn_stage2_group3 sets PLACEMENT_LINKED only with an area it
             * created. without one, the original would leave hit unset, and
             * the port sets it null */
            if (area) {
                hit = area->hits;
            }
#ifndef __MWERKS__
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
            prop->velocity.x = speed * pair->other_direction.x * MOTION_STEP;
            prop->velocity.z = speed * pair->other_direction.z * MOTION_STEP;
            prop->velocity.y = speed * (0.5F * MOTION_STEP);
            prop->spin.x =
                (int)(rand() / RAND_RANGE * (600 * (float)MOTION_STEP));
            prop->spin.y =
                (int)(rand() / RAND_RANGE * (800 * (float)MOTION_STEP));
            prop->spin.z =
                (int)(rand() / RAND_RANGE * (1000 * (float)MOTION_STEP));
            prop->object_state = 0;
            if (!prop->sound && !attract_playback && prop->sound_id >= 0) {
                START_EFFECT(prop->sound, 0, &prop->task, &prop->position, 16,
                             prop->sound_id);
            }
            prop->state = BOUNCE_AIRBORNE;
        }
        prepare_stage2_bounce(prop);
        break;
    case BOUNCE_AIRBORNE: {
        float *position_z;
        float *position_y;
        unsigned spin_y;
        unsigned spin_z;

        /* BOUNCE_FALL spells this step plainly. the pointers and offsets
         * here hold CodeWarrior to the original's code */
        position_z = &prop->position.z;
        position_y = &prop->position.y;
        ++prop->timer;
        prop->velocity.y -= PROP_GRAVITY * MOTION_STEP;
        prop->position.x += prop->velocity.x;
        (*position_y) += prop->velocity.y;
        (*position_z) += prop->velocity.z;
        prop->rotation.x += prop->spin.x;
        spin_y = MEMBER_OFFSET(Stage2Bounce, spin.y);
        spin_z = MEMBER_OFFSET(Stage2Bounce, spin.z);
        prop->rotation.y = (*(int *)((char *)prop + spin_y)) + prop->rotation.y;
        prop->rotation.z = (*(int *)((char *)prop + spin_z)) + prop->rotation.z;
        if (prop->velocity.y < 0 && prop->contacts) {
            prop->velocity.y = -(prop->velocity.y * REBOUND);
            prop->spin.x = -200;
            (*(int *)((char *)prop + spin_y)) = 200;
            (*(int *)((char *)prop + spin_z)) = -300;
            prop->state = BOUNCE_FALL;
        }
        if (prop->timer > GAME_TICKS_PER_SECOND) {
            prop->state = BOUNCE_REMOVE;
        }
        prepare_stage2_bounce(prop);
        break;
    }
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
        prepare_stage2_bounce(prop);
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
