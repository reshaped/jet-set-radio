#ifdef NONMATCHING
#include <limits.h>
#endif
#include "event/attract.h"
#include "enemy/enemy_sound.h"
#include "sound/playback.h"

SoundEffect *play_npc_sound(Task *parent, Vec3 *position, int sound)
{
    if (attract_playback) {
        return 0;
    }
#ifdef NONMATCHING
    if (sound == INT_MIN) {
        return 0;
    }
#endif
    /* a negative sound plays its magnitude from bank 17, BANK_STAGE_MIDI.
     * any other plays from bank 16, BANK_STAGE_SHOT */
    if (sound < 0) {
        return play_effect(0, parent, position, 17, -sound, -1);
    }
    return play_effect(0, parent, position, 16, sound, -1);
}
