/* the skater's command in a tick's draw list. the list outlives the tick, so
 * the command draws from its own copy of the pose */
#ifndef JGR_PLAYER_COMMAND_H
#define JGR_PLAYER_COMMAND_H

#include "player/player.h"
#include "task/queue.h"
#include "motion/allocate.h"

/* the command owns pose. its texture lists and models are the Player's and
 * its stage target's */
typedef struct {
    Command command;
    PoseHeader *pose;
    TextureList *textures;
    Model *model, *overlay;
    TextureList *target_textures;
    Model *target_model;
} PlayerCommand;

/* create_command's callbacks. init copies Player.current_pose, and the port
 * cancels the command when the copy fails. destroy frees the copy */
void init_player_command(Player *, PlayerCommand *);
void destroy_player_command(PlayerCommand *);
void draw_player_command(PlayerCommand *);

#endif
