#ifndef JGR_PLAYER_SELECTION_H
#define JGR_PLAYER_SELECTION_H

#include "task/scene.h"
#include "motion/motion.h"
#include "textures/lists.h"

enum { PLAYER_MODEL_NORMAL, PLAYER_MODEL_ALTERNATE };

/* the current_ calls take the skater from TASK_SCENE, and never return
 * without it. mode is a PLAYER_MODEL_ outfit, and a call given any other
 * value never returns. both outfits take player_model_4 as the shadow, and no
 * output may be null */
void current_player_models(int mode, Model **model, Model **shadow,
                           TextureList **texture);
void select_player_models(int player, int mode, Model **model, Model **shadow,
                          TextureList **texture);
/* motion must not be null */
void current_player_motion(int id, Motion **motion);
void lookup_player_motion(int player, int id, Motion **motion);
/* effect is below PLAYER_EFFECT_COUNT, and a null output is skipped */
void player_effect_assets(int effect, Model **model, TextureList **texture,
                          Motion **motion);

#endif
