#ifndef JGR_SCRIPT_SOUND_H
#define JGR_SCRIPT_SOUND_H

#include "system/member_offset.h"
#include "sound/playback.h"

/* a sound kept for good counts down from this many ticks, over two years at
 * 30 a second */
#define KEPT_SOUND_TICKS 0x7fffffff

/* CodeWarrior's script_sound_bank and KEEP_SCRIPT_SOUND are asm, which loads
 * and stores through the registers the original uses */
#ifdef __MWERKS__
static inline int script_sound_bank(register int *banks, int id)
{
    register int offset = id * sizeof(int);
    register int bank;
    /* clang-format off */
    asm {
        MOV offset, R2
        MOV.L @(banks,R2), R7
        MOV R7, bank
    }
    /* clang-format on */
    return bank;
}

static inline void keep_script_sound(register void *owner, register int offset)
{
    register int ticks = KEPT_SOUND_TICKS;
    /* clang-format off */
    asm {
        MOV ticks, R2
        MOV.L R2, @(offset,owner)
    }
    /* clang-format on */
}
#define KEEP_SCRIPT_SOUND(type, owner)                                         \
    keep_script_sound(owner, MEMBER_OFFSET(type, sound_ticks))
#else
#define script_sound_bank(banks, id) ((banks)[id])
#define KEEP_SCRIPT_SOUND(type, owner) ((owner)->sound_ticks = KEPT_SOUND_TICKS)
#endif

/* set owner's sound to replacement, deleting the sound owner had. the sound
 * lasts duration ticks, or KEPT_SOUND_TICKS when duration is 0 or less. a
 * null replacement leaves owner as it was. type is owner's struct, for
 * KEEP_SCRIPT_SOUND's offset of sound_ticks. owner, replacement and duration
 * are evaluated more than once */
#define REPLACE_SCRIPT_SOUND(type, owner, replacement, duration)               \
    do {                                                                       \
        if (replacement) {                                                     \
            if ((owner)->sound)                                                \
                delete_task(&(owner)->sound->task);                            \
            (owner)->sound = (replacement);                                    \
            if ((duration) <= 0)                                               \
                KEEP_SCRIPT_SOUND(type, owner);                                \
            else                                                               \
                (owner)->sound_ticks = (duration);                             \
        }                                                                      \
    } while (0)

#endif
