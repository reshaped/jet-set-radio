#include "archives/buffers.h"
#include "editor/editor2d.h"
#include "menu/challenge_data.h"
#include "draw/sprites.h"
#include "draw/texture_buffer.h"
#include "motion/motion.h"
#include "draw/game_buffer.h"

#define MODEL_SLOT(offset) ((Model **)(game_buffer + (offset)))
#define KEY_MOTION_SLOT(offset) ((KeyMotion **)(game_buffer + (offset)))
#define EDITOR_SPRITE_SLOT(offset) ((SpriteList **)(markedit_buffer + (offset)))

Vec3 garage_culling_center = {0, 10.0F, 0};

#pragma aligndata8(route_marker_models)
Model **route_marker_models[6] = {
    MODEL_SLOT(0x54), MODEL_SLOT(0x60), MODEL_SLOT(0x68), 0, 0, 0};
KeyMotion **route_marker_motions[6] = {KEY_MOTION_SLOT(0x5c),
                                       KEY_MOTION_SLOT(0x64),
                                       KEY_MOTION_SLOT(0x6c),
                                       0,
                                       0,
                                       0};

Vec3 route_marker_positions[2] = {{320.0F, 70.0F, -2.0F},
                                  {320.0F, 150.0F, -1.2F}};

int graffiti_width[3] = {128, 256, 512};
int graffiti_height[3] = {128, 128, 128};
int preview_width[3] = {128, 256, 512};
int preview_height[3] = {128, 128, 128};
/* each size's preview is centered on x = 320 */
float preview_x[3] = {256.0F, 192.0F, 64.0F};
float preview_y[3] = {128.0F, 128.0F, 128.0F};
float preview_depth[4] = {-30000.0F, -4.0F, 0.0F, -10.0F};

/* the layers' pixels lie in enemy_buffer, 0x40000 bytes apart. that is twice
 * what a 512 by 128 layer of 16-bit pixels takes */
#define CANVAS(offset) ((unsigned short *)(enemy_buffer + (offset)))
CanvasSet editor_canvases = {{
    {512, 128, 545, CANVAS(0)},
    {512, 128, 546, CANVAS(0x40000)},
    {512, 128, 547, CANVAS(0x80000)},
    {512, 128, 548, CANVAS(0xc0000)},
}};

SpriteList **editor_size_sprites[4] = {EDITOR_SPRITE_SLOT(0x15c),
                                       EDITOR_SPRITE_SLOT(0x158),
                                       EDITOR_SPRITE_SLOT(0x160), 0};

char *editor_names[13] = {
    editor_labels.beat,  editor_labels.gum,   editor_labels.corn,
    editor_labels.combo, editor_labels.code,  editor_labels.nuts,
    editor_labels.reco,  editor_labels.bis,   editor_labels.yo_yo,
    editor_labels.pench, editor_labels.empty, editor_labels.empty,
    editor_labels.empty};

ChallengeOrder challenge_order = {{0, 1, 2, 3, 6, 14, 4, 5, 8, 7, 9}};
#if defined(JGR_EU) || defined(JGR_JP)
ChallengeVoices challenge_voices = {{SKATER_VOICE_IDS, 10, 10}};
#else
ChallengeVoices challenge_voices = {{SKATER_VOICE_IDS, 10, 11}};
#endif
ChallengeStages challenge_stage_groups = {{0, 1, 0, 0, 2, 2, 1, 1, 1, 2}};
ChallengeStages challenge_stage_indices = {{6, 6, 5, 6, 5, 6, 4, 5, 5, 10}};

EditorLabels editor_labels = {"BEAT(EREKI)", "GUM",   "CORN", "COMBO",
                              "CODE",        "NUTS",  "RECO", "BIS",
                              "YO_YO",       "PENCH", "",     "$c[0]\x81\x48"};
