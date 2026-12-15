#include "archives/buffers.h"
#include "save/models.h"
#include "player/player_spawn.h"
#include "motion/motion.h"
#include "textures/lists.h"
#include "save/scene.h"
#include "task/transition.h"

int slot_input_task_ids[PLAYER_SLOT_COUNT] = {
    TASK_PLAYER_INPUT, TASK_PLAYER_INPUT + 1, TASK_PLAYER_INPUT + 2,
    TASK_PLAYER_INPUT + 3};
int slot_player_task_ids[PLAYER_SLOT_COUNT] = {
    TASK_PLAYER, TASK_PLAYER + 1, TASK_PLAYER + 2, TASK_PLAYER + 3};
int slot_prompt_task_ids[PLAYER_SLOT_COUNT] = {115, 156, 197, 238};
int slot_last_point_task_ids[PLAYER_SLOT_COUNT] = {155, 196, 237, 278};

int panel_capture_masks[3] = {TEXTURE_C, TEXTURE_B, TEXTURE_A};
int panel_banks[3] = {GRF_CREDITS_C, GRF_CREDITS_B, GRF_CREDITS_A};

#define MODEL(offset) ((Model **)(option_buffer + (offset)))
#define MOTION(offset) ((Motion **)(option_buffer + (offset)))

/* animate_once stops at the first null motion, so the intro never draws its
 * last model, MODEL(0x00c) */
Model **option_intro_models[] = {MODEL(0x000),
                                 MODEL(0x220),
                                 MODEL(0x214),
                                 MODEL(0x208),
                                 MODEL(0x22c),
                                 MODEL(0x00c),
                                 0};
Motion **option_intro_motions[] = {MOTION(0x004),
                                   MOTION(0x224),
                                   MOTION(0x218),
                                   MOTION(0x20c),
                                   MOTION(0x230),
                                   0,
                                   0};
Model **option_entry_models[] = {MODEL(0x220), MODEL(0x214), MODEL(0x208),
                                 MODEL(0x22c), 0};
Motion **option_entry_motions[] = {MOTION(0x224), MOTION(0x218), MOTION(0x20c),
                                   MOTION(0x230), 0};
Model **option_label_models[] = {MODEL(0x000), MODEL(0x00c), MODEL(0x008), 0};
Motion **option_label_motions[4] = {0};
Model **option_select_models[] = {MODEL(0x220), MODEL(0x214), MODEL(0x208),
                                  MODEL(0x22c), 0};
Motion **option_select_motions[] = {MOTION(0x228), MOTION(0x21c), MOTION(0x210),
                                    0, 0};
Model **option_title_models[] = {MODEL(0x000), 0};
Motion **option_title_motions[2] = {0};

SaveHandlers save_handlers[2] = {
    {update_save, draw_save, init_save, destroy_save},
    {update_load, draw_load, init_load, destroy_load}};
