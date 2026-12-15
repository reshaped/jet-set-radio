#ifndef JGR_PLAYER_GROUND_FRAME_H
#define JGR_PLAYER_GROUND_FRAME_H

#include "player/player_contact_motion.h"
#include "collision/model.h"
#include "motion/angles.h"

/* GROUND_FRAME() applies the skater's probe frame to the current matrix, with
 * the caller's player. the frame stands at Player.position plus
 * collision_offset, and tilts by angle_x and angle_z. it faces the heading
 * plus a half turn, and probe_delta then moves it in its own axes */
#define GROUND_FRAME()                                                         \
    translate(player->position.x + player->collision_offset.x,                 \
              player->position.y + player->collision_offset.y,                 \
              player->position.z + player->collision_offset.z);                \
    rotate_x(player->angle_x);                                                 \
    rotate_z(player->angle_z);                                                 \
    rotate_y(player->angle + ANGLE_HALF_TURN);                                 \
    translate(player->probe_delta.x, player->probe_delta.y,                    \
              player->probe_delta.z)

#endif
