#include "timing.h"
#include "sound/effect_call.h"
#include "stages/kogane/track_prop.h"
#include "collision/bodies.h"
#include "system/member_offset.h"

static inline SoundEffect *play_track_impact(TrackProp *prop, int channel)
{
#ifdef __MWERKS__
    register int id;
    SoundEffect *playing;

    push_int_argument(channel);
    /* noreorder keeps the load of sound_id between the push of channel and
     * the MOV.L that pushes id */
    /* clang-format off */
    asm { .set noreorder }
    /* clang-format on */
    id = prop->sound_id;
    /* clang-format off */
    asm {
        .set reorder
        MOV.L id, @-R15
    }
    /* clang-format on */
    playing = effect_call()(0, &prop->task, &prop->position, 16);
    pop_argument_pair();
    return playing;
#else
    return play_effect(0, &prop->task, &prop->position, 16, prop->sound_id,
                       channel);
#endif
}

/* a falling prop that touches something rebounds upward at REBOUND times
 * its speed */
#define REBOUND 0.6F

void update_stage2_track_prop(TrackProp *prop)
{
    Hit *hit;

    switch (prop->state) {
    case BOUNCE_IDLE:
        hit = prop->hits;
        if (hit) {
            int spin_y = PROP_SPIN_Y;
            unsigned y_offset = MEMBER_OFFSET(TrackProp, spin.y);
            int spin_z = PROP_SPIN_Z;
            unsigned z_offset = MEMBER_OFFSET(TrackProp, spin.z);
            int channel = -1;

            do {
                if (hit->id == TASK_PLAYER) {
                    PairHit *pair = (PairHit *)hit->data;
                    float speed = pair->other_speed;

                    prop->timer = 0;
                    prop->velocity.x = speed * pair->other_direction.x;
                    prop->velocity.y = speed * 0.5F;
                    prop->velocity.z = speed * pair->other_direction.z;
                    prop->spin.x = PROP_SPIN_X;
                    *(int *)((char *)prop + y_offset) = spin_y;
                    *(int *)((char *)prop + z_offset) = spin_z;
                    prop->sound = play_track_impact(prop, channel);
                    prop->state = BOUNCE_AIRBORNE;
                }
                hit = hit->next;
            } while (hit);
        }
        prepare_stage2_track_prop(prop);
        break;
    case BOUNCE_AIRBORNE: {
        unsigned spin_y;
        unsigned spin_z;

        /* BOUNCE_FALL spells this step plainly. the offsets here and in
         * BOUNCE_IDLE hold CodeWarrior to the original's code */
        ++prop->timer;
        prop->velocity.y -= PROP_GRAVITY * MOTION_STEP;
        prop->position.x += prop->velocity.x;
        prop->position.y += prop->velocity.y;
        prop->position.z += prop->velocity.z;
        prop->rotation.x += prop->spin.x;
        spin_y = MEMBER_OFFSET(TrackProp, spin.y);
        spin_z = MEMBER_OFFSET(TrackProp, spin.z);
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
        prepare_stage2_track_prop(prop);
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
        prepare_stage2_track_prop(prop);
        break;
    case BOUNCE_REMOVE:
        delete_task(&prop->task);
        break;
    }
    prop->frame += MOTION_STEP;
    if (prop->frame > prop->track->frames - 1) {
        prop->frame = 0;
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
