#ifndef JGR_IMPACT_DIRECTION_H
#define JGR_IMPACT_DIRECTION_H

#include "stages/view.h"
#include "runtime.h"
#include "motion/angles.h"
#include "stages/swing_fields.h"

typedef struct {
    Vec3 facing;
    Vec3 axis;
} PropDirections;

#ifdef __MWERKS__
/* read a component of the caller's PropDirections, which must lie at R15,
 * the bottom of its frame */
static inline float facing_component(register int offset)
{
    register float value;
    /* clang-format off */
    asm {
        MOV offset, R1
        ADD R15, R1
        FMOV.S @R1, FR0
        FMOV FR0, value
    }
    /* clang-format on */
    return value;
}

static inline float velocity_z(register float *field)
{
    register float z;
    /* clang-format off */
    asm {
        MOV field, R0
#ifdef KEEP_CROSS
        FMOV.S @R0, FR15
        FMOV FR15, z
#else
        FMOV.S @R0, z
#endif
    }
    /* clang-format on */
    return z;
}

typedef float (*Absolute)(float);

static inline Absolute impact_absolute(void)
{
    register Absolute fn;
    /* clang-format off */
    asm {
        MOV.L fabsf, R0
        MOV R0, fn
    }
    /* clang-format on */
    return fn;
}

/* this FACING reads the PropDirections at R15, so v goes unread */
#define FACING(v, component)                                                   \
    facing_component(MEMBER_OFFSET(PropDirections, facing.component))
#else
#define FACING(v, component) ((v).facing.component)
#define velocity_z(field) (*(field))
#define impact_absolute() fabsf
#endif

#endif
