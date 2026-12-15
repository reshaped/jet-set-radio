#include "player/player_assets.h"

#define DEFAULT_MODEL(n)                                                       \
    Model *player_model_##n(int id)                                            \
    {                                                                          \
        return find_player_assets(id)->models[n][0];                           \
    }
/* the original doesn't test variant, so one of PLAYER_ASSET_VARIANTS or more
 * reads past set n. the port returns null for it */
#ifdef NONMATCHING
#define VARIANT_MODEL(n)                                                       \
    Model *player_model_##n##_variant(int id, unsigned variant)                \
    {                                                                          \
        if (variant >= PLAYER_ASSET_VARIANTS) {                                \
            return 0;                                                          \
        }                                                                      \
        return find_player_assets(id)->models[n][1 + variant];                 \
    }
#else
#define VARIANT_MODEL(n)                                                       \
    Model *player_model_##n##_variant(int id, unsigned variant)                \
    {                                                                          \
        return (&find_player_assets(id)->models[n][1])[variant];               \
    }
#endif

DEFAULT_MODEL(0)
DEFAULT_MODEL(2)
DEFAULT_MODEL(4)
DEFAULT_MODEL(5)
DEFAULT_MODEL(1)
DEFAULT_MODEL(3)

VARIANT_MODEL(0)
VARIANT_MODEL(2)
VARIANT_MODEL(4)
VARIANT_MODEL(5)
VARIANT_MODEL(1)
VARIANT_MODEL(3)

Motion **player_motions(int id)
{
    return find_player_assets(id)->motions;
}
Motion **player_extra_motions(int id)
{
    return find_player_assets(id)->extra_motions;
}
struct CollisionModel *player_collision_tree(int id)
{
    return find_player_assets(id)->collision;
}
struct CollisionModel *player_extra_collision_tree(int id)
{
    return find_player_assets(id)->extra_collision;
}
struct StageObject *player_target_object(int id)
{
    return find_player_assets(id)->target;
}
int *player_grind_list(int id)
{
    return find_player_assets(id)->trick_lists[0];
}
int *player_alt_grind_list(int id)
{
    return find_player_assets(id)->trick_lists[1];
}
int *player_air_list(int id)
{
    return find_player_assets(id)->trick_lists[2];
}
int *player_alt_air_list(int id)
{
    return find_player_assets(id)->trick_lists[3];
}
KeyAsset **player_keys(int id)
{
    return find_player_assets(id)->keys;
}

#define DEFAULT_TEXTURE(n)                                                     \
    TextureList *player_texture_##n(int id)                                    \
    {                                                                          \
        return find_player_textures(id)->textures[n][0];                       \
    }
/* the arms differ as VARIANT_MODEL's do */
#ifdef NONMATCHING
#define VARIANT_TEXTURE(n)                                                     \
    TextureList *player_texture_##n##_variant(int id, unsigned variant)        \
    {                                                                          \
        if (variant >= PLAYER_ASSET_VARIANTS) {                                \
            return 0;                                                          \
        }                                                                      \
        return find_player_textures(id)->textures[n][1 + variant];             \
    }
#else
#define VARIANT_TEXTURE(n)                                                     \
    TextureList *player_texture_##n##_variant(int id, unsigned variant)        \
    {                                                                          \
        return (&find_player_textures(id)->textures[n][1])[variant];           \
    }
#endif

DEFAULT_TEXTURE(0)
DEFAULT_TEXTURE(2)
DEFAULT_TEXTURE(1)
DEFAULT_TEXTURE(3)
DEFAULT_TEXTURE(4)
DEFAULT_TEXTURE(5)

VARIANT_TEXTURE(0)
VARIANT_TEXTURE(2)
VARIANT_TEXTURE(1)
VARIANT_TEXTURE(3)
VARIANT_TEXTURE(5)

TextureList *effect_texture(unsigned index)
{
    TextureList *list;
    if (EFFECT_TEXTURES->magic != EFTX) {
        for (;;) {
        }
    }
    list = EFFECT_TEXTURES->lists[index];
    if (list) {
        return list;
    }
    for (;;) {
    }
}
