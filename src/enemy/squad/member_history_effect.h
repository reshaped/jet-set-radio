#ifndef JGR_MEMBER_HISTORY_EFFECT_H
#define JGR_MEMBER_HISTORY_EFFECT_H

#include "enemy/enemy_history_effect.h"

#ifdef __MWERKS__
/* the address of the local at R15 + offset, once push_result has moved R15
 * down a word */
static inline Vec3 *stack_origin(unsigned offset)
{
    register char *sp;
    /* clang-format off */
    asm { MOV R15, sp }
    /* clang-format on */
    return (Vec3 *)(sp + (sizeof(int *) + offset));
}

static inline unsigned sample_index(register unsigned *slot)
{
    register unsigned index;
    /* clang-format off */
    asm {
        MOV.L @slot, R3
        MOV R3, index
    }
    /* clang-format on */
    return index;
}

static inline Vec3 *history_base(void)
{
    register Vec3 *base;
    /* clang-format off */
    asm {
        MOV.L enemy_player_history, R2
        MOV R2, base
    }
    /* clang-format on */
    return base;
}

/* origin must lie offset bytes above R15 in the caller's frame.
 * CodeWarrior's arms of AIM_AT_SAMPLE and FIRE_AT_SAMPLE reach it by offset,
 * for the original's bytes. the port's arms reach it by name */
#define AIM_AT_SAMPLE(origin, offset, index, owner, result)                    \
    do {                                                                       \
        unsigned component;                                                    \
        push_result(result);                                                   \
        component = ((int)(index) << 1) + (index);                             \
        effect_call()(                                                         \
            stack_origin(offset),                                              \
            (Vec3 *)((char *)history_base() + component * sizeof(float)),      \
            BEAM_PROBE, history_owner(&(owner))->type);                        \
        pop_argument();                                                        \
    } while (0)

#define FIRE_AT_SAMPLE(origin, offset, mode, owner)                            \
    do {                                                                       \
        unsigned index = enemy_history_index;                                  \
        push_result(0);                                                        \
        effect_call()(stack_origin(offset), BEAM_SAMPLE(index), mode,          \
                      (owner)->type);                                          \
        pop_argument();                                                        \
    } while (0)
#else
static inline unsigned sample_index(unsigned *slot)
{
    return *slot;
}

#define AIM_AT_SAMPLE(origin, offset, index, owner, result)                    \
    create_enemy_beam_effect(&(origin), &enemy_player_history[index],          \
                             BEAM_PROBE, (owner)->type, result)
#define FIRE_AT_SAMPLE(origin, offset, mode, owner)                            \
    create_enemy_beam_effect(&(origin),                                        \
                             &enemy_player_history[enemy_history_index], mode, \
                             (owner)->type, 0)
#endif

#endif
