#include "enemy/enemy_sound_slots.h"
#include "effect/effect_code.h"

#pragma aligndata8(enemy_sound_codes)
int enemy_sound_codes[] = {
    PACK_EFFECT(-1, 18), PACK_EFFECT(-1, 12), 0,
    PACK_EFFECT(-1, 0),  PACK_EFFECT(-1, 1),  PACK_EFFECT(-1, 2),
    PACK_EFFECT(-1, 13), PACK_EFFECT(-1, 15), PACK_EFFECT(9, 5),
    PACK_EFFECT(10, 4),  PACK_EFFECT(21, 9),  PACK_EFFECT(22, 4),
    PACK_EFFECT(22, 5)};
