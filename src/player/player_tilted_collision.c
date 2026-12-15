#include "player/player_contact_motion.h"
#include "collision/motion_call.h"

/* the collision group's pitch at a fade of 1: ANGLE_HALF_TURN, as a float */
#define FADE_TILT 32768.0F

/* player_knockdown and update_knockdown call this for a knocked-down
 * skater. player_knockdown sets fade to 1. update_knockdown lowers it before
 * each call, by a step that reaches 0 in 1.5 seconds */
void update_player_tilted_collision(Player *player)
{
    int tilt;
    player_update_recovery_ground(player);
    tilt = player->fade * FADE_TILT;
    njPushMatrixEx();
    translate(player->effect_position.x + player->collision_offset.x,
              player->effect_position.y + player->collision_offset.y,
              player->effect_position.z + player->collision_offset.z);
    rotate_x(player->angle_x);
    rotate_z(player->angle_z);
    rotate_y(player->angle);
    rotate_x(tilt);
    REGISTER_MOTION(collision_call, player->collision_group, 0, 0,
                    &player->hits, player->task.id);
    njPopMatrixEx();
    /* update_player_spray_target runs twice in this function: first through
     * player_update_recovery_ground and player_update_ground, then here.
     * the first run's query leaves player->target null, so the second sets
     * can_spray to 0 */
    update_player_spray_target(player);
}
