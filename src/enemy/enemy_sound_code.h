#ifndef JGR_ENEMY_SOUND_CODE_H
#define JGR_ENEMY_SOUND_CODE_H

#include "enemy/enemy_sound.h"
#include "sound/playback.h"
#include "archives/enemy_cache.h"

#ifdef __MWERKS__
#pragma inline_depth(4)
#endif

static inline int enemy_sound_sample(register int code)
{
#ifdef __MWERKS__
    register int sample;
    /* clang-format off */
    asm {
        EXTU.W code, R2
        MOV R2, sample
    }
    /* clang-format on */
    return sample;
#else
    return code & 0xffff;
#endif
}

static inline int enemy_sound_group(register int code)
{
#ifdef __MWERKS__
    register int group;
    register int shift = -16;
    /* clang-format off */
    asm {
        MOV code, group
        SHAD shift, group
    }
    /* clang-format on */
    return group;
#else
    return code >> 16;
#endif
}

static inline SoundEffect *play_packed_enemy_sound(Task *parent, Vec3 *position,
                                                   int code, int common_type,
                                                   int group_type)
{
    int group, slot, sample;
    if (code < 0) {
        sample = enemy_sound_sample(code);
        /* bank 15 is BANK_ENEMY_MIDI */
        return play_effect(common_type, parent, position, 15, sample, -1);
    }

    group = enemy_sound_group(code);
#ifdef NONMATCHING
    if ((unsigned)group >= ENEMY_SOUND_CHANNELS) {
        return 0;
    }
#endif
    if (group == ENEMY_SOUND_ROKKAKU) {
        slot = 0;
    } else if (group == ENEMY_SOUND_FINAL) {
        slot = 1;
    } else {
        slot = enemy_bank_slot(group);
#ifdef NONMATCHING
        if ((unsigned)slot >= ENEMY_RESIDENT_SLOTS) {
            return 0;
        }
#endif
    }
    sample = enemy_sound_sample(code);
    /* bank 11 is BANK_ENEMY_1, resident slot 0's sound bank */
    return play_effect(group_type, parent, position, 11 + slot, sample,
                       enemy_sound_channels[group]);
}

#endif
