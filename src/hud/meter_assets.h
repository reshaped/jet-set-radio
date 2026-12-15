#ifndef JGR_METER_ASSETS_H
#define JGR_METER_ASSETS_H

#include "draw/sprites.h"
#include "motion/motion.h"
#include "hud/hud_meters.h"

/* digit_sprites[style] is a DigitStyle's bank, whose slot n holds digit n.
 * the DIGITS_TIME bank also holds the decimal point, in the slot after 9.
 * separator_sprites[style] holds a slot for each DigitSeparator */
extern SpriteSlot *digit_sprites[], *separator_sprites[];
/* countdown_models holds a slot for each step from COUNTDOWN_THREE to
 * COUNTDOWN_GO, then a null. timer_positions[mode] places a timer in that
 * mode, x at its right edge */
extern Model **countdown_models[COUNTDOWN_MODEL_COUNT + 1];
extern Vec3 timer_positions[TIMER_MODE_COUNT];

/* game_buffer holds these pointers, which the loader fills from GAME.AFS */
extern SpriteList *game_meter_sprite;
extern SpriteList *game_spray_count_sprite, *game_spray_sprite;

/* a spray can pickup launches with this force. a spring of this stiffness
 * then pulls it to the screen's lower left corner, at the gauge's depth */
extern float spray_launch_force, spray_spring_stiffness;
/* the angle the can turns about X each tick it flies */
extern int spray_spin_step;
/* the launch force as a vector, which update_spray_pickup builds here */
extern Vec3 spray_launch_vector;

#endif
