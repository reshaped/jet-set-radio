#ifndef JGR_ENEMY_HISTORY_EFFECT_H
#define JGR_ENEMY_HISTORY_EFFECT_H

#include "enemy/enemy_tracking.h"
#include "enemy/beam/beam.h"
#include "enemy/enemy_shared_effect.h"
#include "task/stack.h"
#include "system/member_offset.h"

#ifdef __MWERKS__
#pragma inline_depth(8)

/* create_enemy_beam_effect's four register arguments. a caller pushes the
 * fifth, result, with push_result before it evaluates the others. pop_result
 * drops it after the call */
typedef void (*EffectRegisters)(Vec3 *, Vec3 *, int, unsigned);

static inline void push_result(register int *result)
{
    /* clang-format off */
    asm {
        .set noreorder
        MOV.L result, @-R15
        .set reorder
    }
    /* clang-format on */
}

static inline EffectRegisters effect_call(void)
{
    register EffectRegisters fn;
    /* clang-format off */
    asm { MOV.L create_enemy_beam_effect, fn }
    /* clang-format on */
    return fn;
}

static inline EnemyTask *history_owner(register EnemyTask **slot)
{
    register EnemyTask *owner;
    /* clang-format off */
    asm {
        MOV.L @slot, R3
        MOV R3, owner
    }
    /* clang-format on */
    return owner;
}

static inline void pop_result(void)
{
    register int *sp;
    /* clang-format off */
    asm { MOV R15, sp }
    /* clang-format on */
    ++sp;
    /* clang-format off */
    asm { MOV sp, R15 }
    /* clang-format on */
}

static inline Vec3 *effect_origin(register Task *task)
{
    enum { displacement = MEMBER_OFFSET(BeamTask, origin) };
    register int off;
    /* clang-format off */
    asm {
        MOV.L displacement, R2
        MOV R2, off
    }
    /* clang-format on */
    return (Vec3 *)((char *)task + off);
}
#endif

#endif
