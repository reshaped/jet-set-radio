#include <assert.h>
#include "enemy/enemy_sound.h"
#include "sound/playback.h"
#include "event/script_effects.h"
#include "effect/effect_code.h"

int enemy_sound_channels[ENEMY_SOUND_CHANNELS];
int attract_playback;

static SoundEffect result;
static Task owner;
static Vec3 origin;
static int requests, lookups;
/* the arguments of the last play_effect */
static int played_type, played_bank, played_sound, played_channel;

int enemy_bank_slot(unsigned bank_index)
{
    assert(bank_index == 12);
    ++lookups;
    return 3;
}

SoundEffect *play_effect(int type, Task *parent, Vec3 *position, int bank,
                         int sound, int channel)
{
    assert(parent == &owner && position == &origin);
    ++requests;
    played_type = type;
    played_bank = bank;
    played_sound = sound;
    played_channel = channel;
    return &result;
}

int main(void)
{
    enemy_sound_channels[12] = 9;
    enemy_sound_channels[ENEMY_SOUND_ROKKAKU] = 4;
    enemy_sound_channels[ENEMY_SOUND_FINAL] = 6;

    /* an attract demo silences enemies but not scripts */
    attract_playback = 1;
    assert(!play_enemy_sound(&owner, &origin, PACK_EFFECT(12, 5)));
    assert(!requests && !lookups);
    assert(play_script_enemy_sound(&owner, &origin, PACK_EFFECT(-1, 0xfffe)) ==
           &result);
    assert(played_type == EFFECT_CAMERA && played_bank == BANK_ENEMY_MIDI &&
           played_sound == 0xfffe && played_channel == -1);

    /* a negative code plays its low word from BANK_ENEMY_MIDI.
     * ENEMY_SOUND_ROKKAKU and ENEMY_SOUND_FINAL play from BANK_ENEMY_1 and
     * BANK_ENEMY_2 without a lookup */
    attract_playback = 0;
    assert(play_enemy_sound(&owner, &origin, PACK_EFFECT(-1, 4)) == &result);
    assert(played_type == EFFECT_POSITIONAL && played_bank == BANK_ENEMY_MIDI &&
           played_sound == 4 && played_channel == -1);
    assert(play_enemy_sound(&owner, &origin,
                            PACK_EFFECT(ENEMY_SOUND_ROKKAKU, 0x8000)) ==
           &result);
    assert(played_type == EFFECT_CHANNEL && played_bank == BANK_ENEMY_1 &&
           played_sound == 0x8000 && played_channel == 4);
    assert(play_script_enemy_sound(
               &owner, &origin, PACK_EFFECT(ENEMY_SOUND_FINAL, 2)) == &result);
    assert(played_type == EFFECT_CAMERA_CHANNEL &&
           played_bank == BANK_ENEMY_2 && played_sound == 2 &&
           played_channel == 6);
    assert(!lookups);

    /* any other group plays from BANK_ENEMY_1 plus the slot enemy_bank_slot
     * gives */
    assert(play_script_enemy_sound(&owner, &origin, PACK_EFFECT(12, 0xffff)) ==
           &result);
    assert(played_type == EFFECT_CAMERA_CHANNEL &&
           played_bank == BANK_ENEMY_1 + 3 && played_sound == 0xffff &&
           played_channel == 9);
    assert(requests == 5 && lookups == 1);
    return 0;
}
