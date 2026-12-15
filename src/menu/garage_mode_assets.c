#include "archives/buffers.h"
#include "player/skater.h"
#include "menu/garage_assets.h"
#include "draw/sprite_quad.h"
#include "motion/motion.h"
#include "text/text.h"

extern char garage_mode_combo_name[], garage_mode_record_name[];
/* nothing reads garage_mode_names */
char *garage_mode_names[2] = {garage_mode_combo_name, garage_mode_record_name};

#define SPRITES(offset) ((SpriteList **)(demo_buffer + (offset)))
#define MODEL(offset) ((Model **)(demo_buffer + (offset)))

/* the Combo-or-Cube screen's choice indexes these tables, Combo first, then
 * Cube, as garage_mode_skaters lists them */
SpriteList **garage_mode_headings[2] = {SPRITES(0x37c), SPRITES(0x410)};
SpriteList **garage_mode_numbers[2] = {SPRITES(0x450), SPRITES(0x470)};
/* the camera's eye and target at each choice are these models' positions */
Model **garage_mode_eyes[2] = {MODEL(0x04c), MODEL(0x050)};
Model **garage_mode_targets[2] = {MODEL(0x090), MODEL(0x094)};
int garage_mode_skaters[2] = {SKATER_COMBO, SKATER_CUBE};

static SpritePoint japanese_positions[3] = {
    {376.0F, 296.0F},
    {376.0F, 328.0F},
    {376.0F, 360.0F},
};
static SpritePoint western_positions[3] = {
    {412.0F, 296.0F},
    {412.0F, 328.0F},
    {412.0F, 360.0F},
};
SpritePoint *garage_mode_positions[LANGUAGE_COUNT] = {
    japanese_positions, western_positions, western_positions,
    western_positions,  western_positions, western_positions,
};

char garage_mode_combo_name[] = "COMBO";
char garage_mode_record_name[10] = "RECO";
