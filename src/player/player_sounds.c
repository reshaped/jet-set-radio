#include "player/player_sound.h"

#pragma aligndata8(player_effect_sounds)
int player_effect_sounds[8] = {
#include "content/player_effect_sounds.inc"
};

int player_surface_sounds[64] = {
#include "content/player_surface_sounds.inc"
};
