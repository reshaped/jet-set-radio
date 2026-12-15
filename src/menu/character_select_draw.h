#ifndef JGR_CHARACTER_SELECT_DRAW_H
#define JGR_CHARACTER_SELECT_DRAW_H

#include "menu/character_select.h"
#include "text/text.h"

void draw_skater_stats(CharacterSelect *menu, int slot);
/* draw_character_select calls draw_skater_menu while select_motion_state is
 * SKATER_POSE_IDLE, and draw_skater_animation once a pose begins. so
 * draw_skater_menu's pose cases never run */
void draw_skater_menu(CharacterSelect *menu);
void draw_skater_animation(CharacterSelect *menu);

/* left, current and right are skater IDs: the selection and the nearest
 * available skater on each side. the sprites slide with the letterbox, and
 * nothing is drawn without it */
void draw_skater_panels(CharacterSelect *menu, int left, int current,
                        int right);

/* character_panels and character_labels are indexed by skater ID */
extern SpriteList **character_panels[GARAGE_SKATERS],
    **character_labels[GARAGE_SKATERS];

/* the browse camera's eye and target for each display slot. a pan
 * interpolates between two slots' nodes */
extern Model **character_camera_origins[GARAGE_SKATERS],
    **character_camera_targets[GARAGE_SKATERS];

/* where draw_selection_stats puts the three stat labels, for each language */
extern SpritePoint *character_stat_positions[LANGUAGE_COUNT];

#endif
