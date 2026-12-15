#include "timing.h"
#include "event/script_player.h"
#include "task/draw.h"
#include "motion/allocate.h"

#define INIT_VECTOR(owner, field, value)                                       \
    do {                                                                       \
        ScriptPlayer *dest = (owner);                                          \
        dest->field.x = (value);                                               \
        dest->field.y = (value);                                               \
        dest->field.z = (value);                                               \
    } while (0)

#ifdef __MWERKS__
#pragma opt_common_subs off
#pragma opt_propagation off
#endif
void init_script_player(ScriptPlayer *player)
{
    player->flags = 0;
    player->state = SKATER_NEW;
    player->next_state = -1;
    player->skater = ((Scene *)find_task(TASK_SCENE))->selection.character;
    player->motion = 0;
    player->previous = 0;
    player->frame = 0.0F;
    player->path = 0;
    player->path_frame = 0.0F;

    INIT_VECTOR(player, position, 0.0F);
    INIT_VECTOR(player, rotation, 0);
    INIT_VECTOR(player, scale, 1.0F);
    player->blend_frames = GAME_TICKS_PER_SECOND / 2;

    current_player_models(PLAYER_MODEL_NORMAL, &player->model, &player->shadow,
                          &player->texture);
    current_player_motion(SCRIPT_IDLE_CLIP, &player->motion);
    player->effect_model = 0;
    player->effect_motion = 0;
    player->effect_texture = 0;
    player->effect_frame = 0.0F;
    player->sound = 0;
    player->sound_ticks = 0;

    njUnitMatrix(MATRIX_ARG(player->accessory_matrix));
    player->accessory = ACCESSORY_LOOP;
    player->reserved = -1;
    set_player_accessory(player, player->accessory);
    player->extra_frame = 0.0F;
    player->pose = allocate_motion(player->model, player->motion, 1);
}
