#ifndef JGR_EFFECT_CALL_H
#define JGR_EFFECT_CALL_H

#include "sound/playback.h"
#include "task/stack.h"

/* PLAY_EFFECT and START_EFFECT call play_effect with a channel of -1, and
 * START_EFFECT stores its result. in the original they push the sound and the
 * channel themselves, and call play_effect through a register. the pushes move
 * R15, which addresses the locals, so START_EFFECT stores the result after
 * pop_argument_pair. #pragma inline_depth(8) lets CodeWarrior inline calls 8
 * deep for the rest of each file that includes this header */
#ifdef __MWERKS__
#pragma inline_depth(8)
typedef SoundEffect *(*EffectCall)(int, Task *, Vec3 *, int);

static inline EffectCall effect_call(void)
{
    register EffectCall fn;
    /* clang-format off */
    asm { MOV.L play_effect, fn }
    /* clang-format on */
    return fn;
}

#define PLAY_EFFECT(type, parent, position, bank, sound)                       \
    do {                                                                       \
        push_int_argument(-1);                                                 \
        push_int_argument(sound);                                              \
        effect_call()(type, parent, position, bank);                           \
        pop_argument_pair();                                                   \
    } while (0)

#define START_EFFECT(result, type, parent, position, bank, sound)              \
    do {                                                                       \
        SoundEffect *playing;                                                  \
        push_int_argument(-1);                                                 \
        push_int_argument(sound);                                              \
        playing = effect_call()(type, parent, position, bank);                 \
        pop_argument_pair();                                                   \
        (result) = playing;                                                    \
    } while (0)
#else
#define PLAY_EFFECT(type, parent, position, bank, sound)                       \
    play_effect(type, parent, position, bank, sound, -1)
#define START_EFFECT(result, type, parent, position, bank, sound)              \
    ((result) = PLAY_EFFECT(type, parent, position, bank, sound))
#endif

#endif
