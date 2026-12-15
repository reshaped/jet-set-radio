#ifndef JGR_MOTION_STACK_H
#define JGR_MOTION_STACK_H

#include "motion/mix.h"
#include "motion/bake.h"

#ifdef __MWERKS__
#include "system/member_offset.h"
/* push_motion and pop_motion move R15, so each works only inlined into its
 * caller. inline_depth sets how many levels deep CodeWarrior inlines */
#pragma inline_depth(8)

/* bake_mix's and bake_layers' types without their fifth integer argument.
 * mix_call and layer_call give the two functions' addresses as these types */
typedef int (*MixRegisters)(Model *, Motion *, int, Motion *, float, float,
                            float);
typedef int (*LayerRegisters)(Model *, Motion *, int, Motion *, float, float);

/* CodeWarrior's spelling of the calls to bake_mix and bake_layers. the fifth
 * integer argument of each, other or overlay, goes on the stack. the original
 * pushes it with push_motion before it computes the other arguments. pop_motion
 * drops it after the call */
static inline void push_motion(register Motion *other)
{
    /* clang-format off */
    asm {
        .set noreorder
        MOV.L other, @-R15
        .set reorder
    }
    /* clang-format on */
}

static inline void pop_motion(void)
{
    register char *stack;
    /* clang-format off */
    asm { MOV R15, stack }
    /* clang-format on */
    stack += sizeof(Motion *);
    /* clang-format off */
    asm { MOV stack, R15 }
    /* clang-format on */
}

static inline MixRegisters mix_call(void)
{
    register MixRegisters fn;
    /* clang-format off */
    asm {
        MOV.L bake_mix, R2
        MOV R2, fn
    }
    /* clang-format on */
    return fn;
}

static inline LayerRegisters layer_call(void)
{
    register LayerRegisters fn;
    /* clang-format off */
    asm { MOV.L bake_layers, fn }
    /* clang-format on */
    return fn;
}

/* define name(base), which returns base->field, a frame. CodeWarrior's spelling
 * takes base through R2, and field's offset through R3 */
/* clang-format off */
#define DEFINE_MOTION_FRAME(name, type, field)                          \
    static inline float name(register type *base)                       \
    {                                                                   \
        enum { displacement = MEMBER_OFFSET(type, field) };             \
        register type *owner;                                           \
        register int offset;                                            \
        asm { MOV base, R2 }                                            \
        asm { MOV R2, owner }                                           \
        asm { MOV.L displacement, R3 }                                  \
        asm { MOV R3, offset }                                          \
        return *(float *)((char *)owner + offset);                      \
    }
/* clang-format on */
#else
#define DEFINE_MOTION_FRAME(name, type, field)                                 \
    static inline float name(type *base)                                       \
    {                                                                          \
        return base->field;                                                    \
    }
#endif

#endif
