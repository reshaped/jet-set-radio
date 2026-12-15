#include "event/attract.h"
#include "enemy/enemy_sound_code.h"

SoundEffect *play_enemy_sound(Task *parent, Vec3 *position, int code)
{
    if (attract_playback) {
        return 0;
    }
    /* 0 and 5 are the play_effect modes EFFECT_POSITIONAL and
     * EFFECT_CHANNEL */
    return play_packed_enemy_sound(parent, position, code, 0, 5);
}
