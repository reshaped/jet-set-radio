#ifndef JGR_SWING_FIELDS_H
#define JGR_SWING_FIELDS_H

#include "stages/prop_animation.h"
#include "stages/prop_axis.h"

#ifdef __MWERKS__
/* under CodeWarrior, the field accessors below are asm blocks in the
 * registers the original uses. the other arm spells each in C */

static inline float *swing_field(register ActiveProp *prop, register int offset)
{
    register float *field;
    /* clang-format off */
    asm {
        MOV prop, R3
        ADD offset, R3
        MOV R3, field
    }
    /* clang-format on */
    return field;
}

static inline float *swing_at(register ActiveProp *prop, register int offset)
{
    register float *field;
    /* clang-format off */
    asm {
        MOV offset, R2
        MOV prop, field
        ADD R2, field
    }
    /* clang-format on */
    return field;
}

static inline void set_swing_state(register ActiveProp *prop,
                                   register int state, register int offset)
{
    /* clang-format off */
    asm {
        MOV state, R2
        MOV.L R2, @(offset,prop)
    }
    /* clang-format on */
}

#define SWING_FIELD(p, field) swing_field(p, PROP_OFFSET(field))
#define SWING_AT(p, field) swing_at(p, PROP_OFFSET(field))
#define SET_STATE(p, state_value)                                              \
    set_swing_state(p, state_value, PROP_OFFSET(state))
#else
#define SWING_FIELD(p, field) (&(p)->field)
#define SWING_AT(p, field) (&(p)->field)
#define SET_STATE(p, state_value) ((p)->state = (state_value))
#endif

#endif
