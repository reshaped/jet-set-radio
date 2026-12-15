#include "enemy/enemy_sound.h"
#include "sound/playback.h"

/* type indexes enemy_sound_selectors unchecked. the table has no entry for
 * the last two enemy types, ENEMY_CHAIN and ENEMY_HEAVY_HELICOPTER_ALT */
SoundEffect *play_enemy_cue_sound(Task *parent, Vec3 *position, int type,
                                  int cue, int variant)
{
    EnemySoundSelector select = enemy_sound_selectors[type];
    if (select) {
        int code = select(cue, variant);
        if (code != -1) {
            return play_enemy_sound(parent, position, code);
        }
    }
    return 0;
}
