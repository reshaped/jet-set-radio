#include "effect/player_effect_assets.h"
#include "player/player_assets.h"

Model *player_effect_model(int index)
{
    return player_effect_models[index];
}

TextureList *player_effect_texture(unsigned index)
{
    return effect_texture(index);
}
