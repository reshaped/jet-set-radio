/* a prop that a hit swings one way or the other. the includer typedefs
 * ActiveProp and defines:
 * - UPDATE, the function's name, and PREPARE, the prepare it calls
 * - PROP_AXIS, the axis that, turned by the prop's yaw, the hitter's
 *   direction is judged against
 * - SOUND_BANK, the bank of the hit's sound
 * it may define KEY_MOTION, where the hitter's side picks the track, first
 * or second, rather than the sign of scale. it may define
 * RETURN_DISTANCE_SQ, where the motion holds at its end until the stage
 * reference is that squared distance away, then plays back. without it the
 * motion plays through once and rearms */
#include "stages/swing_fields.h"

#ifdef KEY_MOTION
#ifdef __MWERKS__
/* under CodeWarrior, set_track and last_frame are asm blocks in the
 * registers the original uses. the other arm spells each in C */
static inline void set_track(register ActiveProp *prop, register int offset,
                             register KeyMotion *track)
{
    /* clang-format off */
    asm {
        MOV track, R2
        MOV.L R2, @(offset,prop)
    }
    /* clang-format on */
}

static inline unsigned last_frame(register unsigned frames)
{
    register unsigned last;
    /* clang-format off */
    asm {
        MOV frames, R3
        ADD -1, R3
        MOV R3, last
    }
    /* clang-format on */
    return last;
}

#define SET_TRACK(p, track_value) set_track(p, PROP_OFFSET(track), track_value)
#else
#define SET_TRACK(p, track_value) ((p)->track = (track_value))
#define last_frame(frames) ((frames) - 1)
#endif
#endif

void UPDATE(ActiveProp *prop)
{
    Vec3 axis, direction;
    copy_axis(&axis, &PROP_AXIS);
    switch (prop->state) {
    case SWING_IDLE:
        if (prop->hits) {
            /* the first hit's data must be a PairHit. the side of the turned
             * axis its other_direction lies on picks the way the prop swings */
            Vec3 *other = &((PairHit *)prop->hits->data)->other_direction;
            float cross;
            njPushMatrix(0);
            njUnitMatrix(0);
            rotate_y(prop->rotation.y);
            transform_vector(&axis, &direction);
            njPopMatrix(1);
            cross = other->z * direction.x - other->x * direction.z;
#ifdef KEY_MOTION
            SET_TRACK(prop, cross > 0 ? prop->second : prop->first);
#else
            {
                float side = cross > 0 ? -1.0F : 1.0F;
                *SWING_FIELD(prop, scale) = side;
            }
#endif
            *SWING_AT(prop, frame) = 0;
            PLAY_PROP_SOUND(prop, SOUND_BANK);
            SET_STATE(prop, SWING_OPEN);
        }
        break;
    case SWING_OPEN: {
        float *frame = SWING_FIELD(prop, frame);
        float *speed = PROP_FLOAT(prop, speed);
#ifndef RETURN_DISTANCE_SQ
        *frame += *speed;
        if (*frame > prop->track->frames - 1) {
            *SWING_AT(prop, frame) = 0;
            SET_STATE(prop, SWING_IDLE);
        }
        break;
    }
#else
#ifdef KEY_MOTION
        unsigned last;
        *frame += *speed;
        last = last_frame(prop->track->frames);
        if (*frame > last) {
            *PROP_FLOAT(prop, frame) = last;
#else
        float current, last;
        *frame += *speed;
        current = *frame;
        last = prop->motion->frames - 1;
        if (current > last) {
            *frame = last;
#endif
            SET_STATE(prop, SWING_HOLD);
        }
        break;
    }
    case SWING_HOLD:
        if (stage_reference_distance_sq(&prop->position) > RETURN_DISTANCE_SQ) {
            SET_STATE(prop, SWING_CLOSE);
        }
        break;
    case SWING_CLOSE: {
        float *frame = SWING_FIELD(prop, frame);
        *frame -= *SWING_AT(prop, speed);
        if (*frame <= 0) {
            *frame = 0;
#ifndef KEY_MOTION
            *SWING_AT(prop, scale) = 1;
#endif
            SET_STATE(prop, SWING_IDLE);
        }
        break;
    }
#endif
    }
    update_prop_sound(prop);
    PREPARE(prop);
}
