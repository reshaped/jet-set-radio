#ifndef JGR_MEMBER_ACTION_SOUND_H
#define JGR_MEMBER_ACTION_SOUND_H

#include "task/stack.h"
#include "enemy/enemy_sound.h"

#ifdef __MWERKS__
/* CodeWarrior's arm spells out play_enemy_cue_sound's call for the
 * original's bytes. push_variant stacks the fifth argument, the variant,
 * before cue_sound loads the callee's address. the other four go in R4
 * to R7, so this type lists only those */
typedef SoundEffect *(*CueSoundRegisters)(Task *, Vec3 *, int, int);

static inline void push_variant(register int variant)
{
    /* clang-format off */
    asm {
        .set noreorder
        MOV.L variant, @-R15
        .set reorder
    }
    /* clang-format on */
}

static inline CueSoundRegisters cue_sound(void)
{
    register CueSoundRegisters fn;
    /* clang-format off */
    asm { MOV.L play_enemy_cue_sound, fn }
    /* clang-format on */
    return fn;
}

static inline EnemyTask *squad_enemy(register EnemyTask **slot)
{
    register EnemyTask *enemy;
    /* clang-format off */
    asm {
        MOV.L @slot, R2
        MOV R2, enemy
    }
    /* clang-format on */
    return enemy;
}

#define PLAY_MEMBER_SOUND(task, cue, sound)                                    \
    do {                                                                       \
        push_variant(1);                                                       \
        (sound) =                                                              \
            cue_sound()(task, &MEMBER(task)->point.position,                   \
                        squad_enemy(&MEMBER(task)->group->enemy)->type, cue);  \
        pop_argument();                                                        \
    } while (0)
#else
#define PLAY_MEMBER_SOUND(task, cue, sound)                                    \
    ((sound) = play_enemy_cue_sound(task, &MEMBER(task)->point.position,       \
                                    MEMBER(task)->group->enemy->type, cue, 1))
#endif

#endif
