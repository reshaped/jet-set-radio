#ifndef JGR_MENU_TITLE_H
#define JGR_MENU_TITLE_H

#include "draw/sprites.h"
#include "motion/motion.h"
#include "task/task.h"

/* the title's prompt task. update counts from 0 to GAME_TICKS_PER_SECOND,
 * then starts again from 0. draw shows title_prompt while the count is below
 * half a second's ticks and the title's show_prompt is set */
void update_title_prompt(Task *task);
void draw_title_prompt(Task *task);
void set_title_colors(SpriteList *list, unsigned *colors);

extern SpriteList **title_menu_sprites[3];
/* the four corner colors of each resting position */
extern unsigned title_menu_colors[3][4];
/* for each selection, the sprite at each of four positions. a scroll draws
 * the fourth as well, so a choice can wrap from one end to the other */
extern unsigned char title_menu_order[3][4];
/* the positions' y. title_menu_y[0] places a downward scroll, and
 * title_menu_y[1] an upward one and the menu at rest */
extern float title_menu_y[2][4];
/* the save file's name. the title menu starts on Load when drive 0 or 1 holds
 * it */
extern char title_save_name[16];
extern TextureList *title_textures[4];
extern Model **title_models[4];
extern Motion **title_motions[4];
extern SpriteList *title_prompt;
extern TextureList attract_textures;

#endif
