#include "enemy/enemy_sound_code.h"

SoundEffect *play_script_enemy_sound(Task *parent, Vec3 *position, int code)
{
    return play_packed_enemy_sound(parent, position, code, 7, 8);
}
