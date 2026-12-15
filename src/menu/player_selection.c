#include "effect/player_effect_assets.h"
#include "menu/player_selection.h"
#include "player/player_assets.h"
#include "player/player_motion.h"

void current_player_models(int mode, Model **model, Model **shadow,
                           TextureList **texture)
{
    Scene *scene = (Scene *)find_task(TASK_SCENE);
    if (scene) {
        select_player_models(scene->selection.character, mode, model, shadow,
                             texture);
    } else {
        for (;;) {
        }
    }
}

void select_player_models(int player, int mode, Model **model, Model **shadow,
                          TextureList **texture)
{
    switch (mode) {
    case PLAYER_MODEL_NORMAL:
        *model = player_model_0(player);
        *texture = player_texture_0(player);
        *shadow = player_model_4(player);
        break;
    case PLAYER_MODEL_ALTERNATE:
        *model = player_model_2(player);
        *texture = player_texture_2(player);
        *shadow = player_model_4(player);
        break;
    default:
        for (;;) {
        }
    }
}

void current_player_motion(int id, Motion **motion)
{
    Scene *scene = (Scene *)find_task(TASK_SCENE);
    if (scene) {
        lookup_player_motion(scene->selection.character, id, motion);
    } else {
        for (;;) {
        }
    }
}

void lookup_player_motion(int player, int id, Motion **motion)
{
    *motion = player_motions(player)[player_motion_choices[id].normal];
}

void player_effect_assets(int effect, Model **model, TextureList **texture,
                          Motion **motion)
{
    if (model) {
        *model = player_effect_models[effect];
    }
    if (texture) {
        *texture = effect_texture(effect);
    }
    if (motion) {
        *motion = player_effect_motions[effect];
    }
}
