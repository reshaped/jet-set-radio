#include "sound/effect_banks.h"
#include "archives/requests.h"

/* BANK_STAGE_VOICE's sounds as play_effect takes them, which index
 * effect_bank_18 */
enum StageVoice {
    VOICE_OYAJI_005,
    VOICE_OYAJI_006,
    VOICE_BABAA_004,
    VOICE_BABAA_005,
    VOICE_GOJI_013
};

/* the same voices' IDs in partition PART_E_SND_SE */
enum {
    E_SND_SE_BABAA_004,
    E_SND_SE_BABAA_005,
    E_SND_SE_GOJI_013,
    E_SND_SE_OYAJI_005,
    E_SND_SE_OYAJI_006
};
#include "system/member_offset.h"

/* the original's arm spells out its field accesses and table addressing,
 * registers included. the port's arm is the same in plain C.
 * BANK_STAGE_VOICE's case reads sound twice, as the original does.
 * effect_sound reads it through R5 and R3, then GET through R0 and R2 */
#ifdef __MWERKS__
static inline int load_field(register SoundEffect *effect, register int offset)
{
    register int value;
    /* clang-format off */
    asm {
        MOV offset, R0
        MOV.L @(R0,effect), R2
        MOV R2, value
    }
    /* clang-format on */
    return value;
}

static inline void store_field(register SoundEffect *effect,
                               register int offset, register int value)
{
    /* clang-format off */
    asm {
        MOV offset, R0
        MOV value, R2
        MOV.L R2, @(R0,effect)
    }
    /* clang-format on */
}

static inline int effect_sound(register SoundEffect *effect)
{
    register int offset = MEMBER_OFFSET(SoundEffect, sound);
    register int sound;
    /* clang-format off */
    asm {
        MOV offset, R5
        MOV R5, R0
        MOV.L @(R0,effect), R3
        MOV R3, sound
    }
    /* clang-format on */
    return sound;
}

static inline PlaybackInfo *effect_info(register SoundEffect *effect,
                                        register PlaybackInfo *table)
{
    register int id = effect->sound;
    register unsigned offset = ((id << 3) - (unsigned)id) * 4;
    register PlaybackInfo *entry;
    /* clang-format off */
    asm {
        MOV table, R2
        MOV offset, R3
        ADD R2, R3
        MOV R3, entry
    }
    /* clang-format on */
    return entry;
}

#define GET(effect, field) load_field(effect, MEMBER_OFFSET(SoundEffect, field))
#define SET(effect, field, value)                                              \
    store_field(effect, MEMBER_OFFSET(SoundEffect, field), (int)(value))
#else
#define GET(effect, field) ((effect)->field)
#define SET(effect, field, value) ((effect)->field = (value))
#define effect_sound(effect) ((effect)->sound)
#define effect_info(effect, table) bank_sound(table, (effect)->sound)
#endif

#define BANK(bank, driver_bank, table)                                         \
    case bank:                                                                 \
        SET(effect, port_bank, driver_bank);                                   \
        effect->info = effect_info(effect, table);                             \
        break

void lookup_effect(SoundEffect *effect)
{
    switch (GET(effect, bank)) {
        BANK(BANK_SYSTEM, 0, effect_bank_0);
        BANK(BANK_GARAGE, 0, effect_bank_1);
        BANK(BANK_GARAGE_SKATER, 1, effect_bank_2);
        BANK(BANK_GARAGE_CHALLENGE, 2, effect_bank_3);
        BANK(BANK_SKATER, 0, effect_bank_4);
        BANK(BANK_RIVAL, 0, effect_bank_5);
        BANK(BANK_SKATER_VOICE, 1, effect_bank_6);
        BANK(BANK_PLAYBACK_VOICE, 2, effect_bank_7);
        BANK(BANK_RIVAL_VOICE_1, 2, effect_bank_8);
        BANK(BANK_RIVAL_VOICE_2, 3, effect_bank_9);
        BANK(BANK_RIVAL_VOICE_3, 4, effect_bank_10);
    /* these banks have no table. lookup_channel_effect sets their info by the
     * channel */
    case BANK_ENEMY_1:
        SET(effect, port_bank, DRIVER_BANK_ENEMY_1);
        break;
    case BANK_ENEMY_2:
        SET(effect, port_bank, DRIVER_BANK_ENEMY_2);
        break;
    case BANK_ENEMY_3:
        SET(effect, port_bank, DRIVER_BANK_ENEMY_3);
        break;
    case BANK_ENEMY_4:
        SET(effect, port_bank, DRIVER_BANK_ENEMY_4);
        break;
        BANK(BANK_ENEMY_MIDI, 1, effect_bank_15);
        BANK(BANK_STAGE_SHOT, 6, effect_bank_16);
        BANK(BANK_STAGE_MIDI, 2, effect_bank_17);
    case BANK_STAGE_VOICE: {
        int id;
        PlaybackInfo *entry;

        SET(effect, port_bank, PART_E_SND_SE);
        id = effect_sound(effect);
        entry = bank_sound(effect_bank_18, id);
        SET(effect, info, entry);
        switch (GET(effect, sound)) {
        case VOICE_OYAJI_005:
            SET(effect, sound, E_SND_SE_OYAJI_005);
            break;
        case VOICE_OYAJI_006:
            SET(effect, sound, E_SND_SE_OYAJI_006);
            break;
        case VOICE_BABAA_004:
            SET(effect, sound, E_SND_SE_BABAA_004);
            break;
        case VOICE_BABAA_005:
            SET(effect, sound, E_SND_SE_BABAA_005);
            break;
        case VOICE_GOJI_013:
            SET(effect, sound, E_SND_SE_GOJI_013);
            break;
        }
        break;
    }
    }
}
