#include "runtime.h"
#include "enemy/enemy_sound.h"

int select_rocket_sound(int cue, int variant)
{
    switch (cue) {
    case ENEMY_CUE_WAKE:
    case ENEMY_CUE_GROUP_ATTACK:
    case ENEMY_CUE_AIM:
    case ENEMY_CUE_DISPATCH:
        break;
    case ENEMY_CUE_ATTACK:
        if (rand() / RAND_RANGE < 0.5F) {
            return 0x80000;
        }
        return 0x80001;
    case ENEMY_CUE_MOVE:
        if (variant == 1) {
            return ENEMY_SFX_MOVE_SOLO;
        }
        if (variant <= 3) {
            return ENEMY_SFX_MOVE_SMALL;
        }
        return ENEMY_SFX_MOVE_LARGE;
    }
    return -1;
}
