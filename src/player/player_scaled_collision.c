#include "player/player_contact_motion.h"
#include "collision/motion_call.h"

void update_player_scaled_collision(Player *player)
{
    float height;
    player_update_recovery_ground(player);
    height = vector_distance(&player->position, &player->effect_position);
    if (height > MAX_HULL_HEIGHT) {
        height = MAX_HULL_HEIGHT;
    }
    njPushMatrixEx();
    translate(player->position.x + player->collision_offset.x,
              player->position.y + player->collision_offset.y,
              player->position.z + player->collision_offset.z);
    rotate_x(player->angle_x);
    rotate_z(player->angle_z);
    rotate_y(player->angle);
    scale_y(height);
    REGISTER_MOTION(collision_call, player->collision_group, 0, 0,
                    &player->hits, player->task.id);
    njPopMatrixEx();
    update_player_spray_target(player);
}
