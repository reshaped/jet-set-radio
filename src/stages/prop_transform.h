#ifndef JGR_PROP_TRANSFORM_H
#define JGR_PROP_TRANSFORM_H

#include "system/member_offset.h"

/* the includer typedefs ActiveProp to its prop type first. under
 * CodeWarrior, the field accessors below are asm blocks in the registers the
 * original uses. the other arm spells each in C */
#ifdef __MWERKS__
#pragma inline_depth(8)
#define PROP_OFFSET(field) MEMBER_OFFSET(ActiveProp, field)

static inline float *lod_field(register ActiveProp *prop, register int offset)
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

static inline void set_model(register ActiveProp *prop, register int from,
                             register int to)
{
    /* clang-format off */
    asm {
        MOV from, R0
        MOV.L @(R0,prop), R2
        MOV.L R2, @(to,prop)
    }
    /* clang-format on */
}

static inline void set_textures(register ActiveProp *prop, register int from,
                                register int to)
{
    /* clang-format off */
    asm {
        MOV.L @(from,prop), R2
        MOV to, R3
        MOV R3, R0
        MOV.L R2, @(R0,prop)
    }
    /* clang-format on */
}

static inline float read_x(register float *field)
{
    register float value;
    /* clang-format off */
    asm {
        MOV field, R2
        FMOV.S @R2, value
    }
    /* clang-format on */
    return value;
}

static inline float read_y(register float *field)
{
    register float value;
    /* clang-format off */
    asm {
        MOV field, R3
        FMOV.S @R3, value
    }
    /* clang-format on */
    return value;
}

static inline float read_z(register float *field)
{
    register float value;
    /* clang-format off */
    asm {
        MOV field, R4
        FMOV.S @R4, value
    }
    /* clang-format on */
    return value;
}

static inline float *position_z(register ActiveProp *prop, register int offset)
{
    register float *field;
    /* clang-format off */
    asm {
        MOV offset, R4
        MOV prop, field
        ADD R4, field
    }
    /* clang-format on */
    return field;
}

typedef void (*Rotation)(void *, int, int, int);

static inline Rotation rotate_xyz(void)
{
    register Rotation fn;
    /* clang-format off */
    asm {
        MOV.L njRotateXYZ, R2
        MOV R2, fn
    }
    /* clang-format on */
    return fn;
}

static inline void clear_list(register ActiveProp *prop, register int zero,
                              register int offset)
{
    /* clang-format off */
    asm {
        MOV zero, R2
        MOV.L R2, @(offset,prop)
    }
    /* clang-format on */
}

static inline void set_center_y(register float *field, register float value)
{
    /* clang-format off */
    asm {
        MOV field, R3
        FMOV.S value, @R3
    }
    /* clang-format on */
}

static inline float load_z(register ActiveProp *prop, register int offset)
{
    register float value;
    /* clang-format off */
    asm {
        MOV offset, R2
        MOV prop, R0
        ADD R2, R0
        FMOV.S @R0, value
    }
    /* clang-format on */
    return value;
}

static inline void set_center_z(register ActiveProp *prop, register int offset,
                                register float value)
{
    /* clang-format off */
    asm {
        MOV offset, R2
        MOV prop, R0
        ADD R2, R0
        FMOV.S value, @R0
    }
    /* clang-format on */
}

#define LOD_DISTANCE_SQUARED(p)                                                \
    (*lod_field(p, PROP_OFFSET(lod_distance_squared)))
#define SET_MODEL(p, src) set_model(p, PROP_OFFSET(src), PROP_OFFSET(model))
#define SET_TEXTURES(p, src)                                                   \
    set_textures(p, PROP_OFFSET(src), PROP_OFFSET(textures))
#define POSITION_Z(p) (*position_z(p, PROP_OFFSET(position.z)))
#define CLEAR_LIST(p, field) clear_list(p, 0, PROP_OFFSET(field))
#define LOAD_Z(p) load_z(p, PROP_OFFSET(position.z))
#define SET_CENTER_Z(p, value)                                                 \
    set_center_z(p, PROP_OFFSET(bounds.center.z), value)
#else
#define LOD_DISTANCE_SQUARED(p) ((p)->lod_distance_squared)
#define SET_MODEL(p, src) ((p)->model = (p)->src)
#define SET_TEXTURES(p, src) ((p)->textures = (p)->src)
#define read_x(field) (*(field))
#define read_y(field) (*(field))
#define read_z(field) (*(field))
#define POSITION_Z(p) ((p)->position.z)
#define rotate_xyz() njRotateXYZ
#define CLEAR_LIST(p, field) ((p)->field = 0)
#define set_center_y(field, value) (*(field) = (value))
#define LOAD_Z(p) ((p)->position.z)
#define SET_CENTER_Z(p, value) ((p)->bounds.center.z = (value))
#endif

#endif
