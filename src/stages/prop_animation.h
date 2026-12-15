#ifndef JGR_PROP_ANIMATION_H
#define JGR_PROP_ANIMATION_H

#include "event/attract.h"
#include "system/member_offset.h"

/* the includer typedefs ActiveProp first. the code below uses its task,
 * position, frame, sound and sound_id fields. under CodeWarrior, the field
 * accessors below are asm blocks in the registers the original uses. the
 * other arm spells each in C */
#ifdef __MWERKS__
#pragma inline_depth(8)

static inline int prop_sound_id(register ActiveProp *prop, register int offset)
{
    register int id;
    /* clang-format off */
    asm {
        MOV.L @(offset,prop), R2
        MOV R2, id
    }
    /* clang-format on */
    return id;
}

static inline int prop_channel(void)
{
    register int channel;
    /* clang-format off */
    asm {
        MOV -1, R2
        MOV R2, channel
    }
    /* clang-format on */
    return channel;
}

static inline void save_prop_sound(register ActiveProp *prop,
                                   register int offset,
                                   register SoundEffect *sound)
{
    /* clang-format off */
    asm {
        MOV offset, R0
        MOV sound, R2
        MOV.L R2, @(R0,prop)
    }
    /* clang-format on */
}

static inline void set_prop_word(register ActiveProp *prop, register int offset,
                                 register int value)
{
    /* clang-format off */
    asm {
        MOV value, R2
        MOV.L R2, @(offset,prop)
    }
    /* clang-format on */
}

static inline float *prop_float(register ActiveProp *prop, register int offset)
{
    register float *field;
    /* clang-format off */
    asm {
        MOV prop, R2
        ADD offset, R2
        MOV R2, field
    }
    /* clang-format on */
    return field;
}

static inline void reset_prop_frame(register ActiveProp *prop,
                                    register int offset, register float zero)
{
    register float *frame;
    /* clang-format off */
    asm {
        MOV offset, R2
        MOV prop, frame
        ADD R2, frame
    }
    /* clang-format on */
    *frame = zero;
}

#define RESET_FRAME(p) reset_prop_frame(p, PROP_OFFSET(frame), 0.0F)
#define PROP_OFFSET(field) MEMBER_OFFSET(ActiveProp, field)
#define SOUND_ID(p) prop_sound_id(p, PROP_OFFSET(sound_id))
#define SAVE_SOUND(p, value) save_prop_sound(p, PROP_OFFSET(sound), value)
#define CLEAR_SOUND(p) set_prop_word(p, PROP_OFFSET(sound), 0)
#define PROP_FLOAT(p, field) prop_float(p, PROP_OFFSET(field))
#else
#define RESET_FRAME(p) ((p)->frame = 0.0F)
#define SOUND_ID(p) ((p)->sound_id)
#define prop_channel() (-1)
#define SAVE_SOUND(p, value) ((p)->sound = (value))
#define CLEAR_SOUND(p) ((p)->sound = 0)
#define PROP_FLOAT(p, field) (&(p)->field)
#endif

#define PLAY_PROP_SOUND(p, bank)                                               \
    do {                                                                       \
        if (!(p)->sound && !attract_playback && SOUND_ID(p) >= 0)              \
            SAVE_SOUND(p, play_effect(0, &(p)->task, &(p)->position, (bank),   \
                                      (p)->sound_id, prop_channel()));         \
    } while (0)

static inline void update_prop_sound(ActiveProp *prop)
{
    if (prop->sound) {
        if (prop->sound->finished) {
            delete_task(&prop->sound->task);
            CLEAR_SOUND(prop);
        } else {
            position_effect(prop->sound, &prop->position);
        }
    }
}

#endif
