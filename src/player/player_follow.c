#include "player/player_contact_motion.h"
#include "draw/matrix.h"
#include "motion/angles.h"
#include "motion/math.h"
#include "motion/vector.h"
#include "player/player.h"
#include "collision/model.h"
#pragma opt_common_subs off

/* follow_moving_target matches a volume within FOLLOW_REACH decimetres. each
 * tick it adds FOLLOW_PULL of the gap to collision_offset. it turns the skater
 * toward the volume's heading by FOLLOW_TURN_STEP at most */
#define FOLLOW_REACH 20
/* 5 degrees, rounded down */
#define FOLLOW_TURN_STEP 910
#define FOLLOW_PULL 0.2F

void player_register_follow(Player *player)
{
    njPushMatrixEx();
    translate(player->follow_position.x + player->collision_offset.x,
              player->follow_position.y + player->collision_offset.y,
              player->follow_position.z + player->collision_offset.z);
    rotate_x(player->angle_x);
    rotate_z(player->angle_z);
    rotate_y(player->follow_angle);
    transform_point(&player->settings->follow_offset, &player->follow_probe);
    njPopMatrixEx();
    register_follow_probe(&player->follow_probe, &player->follow);
}

#define ABS(x) ((x) < 0 ? -(x) : (x))

int follow_moving_target(Player *player, int *too_far)
{
    Vec3 velocity, delta;
    float y, z;
    int angle;

    *too_far = 0;
    switch (player->motion) {
    case ACTION_COAST:
    case ACTION_FOLLOW_TURN:
    case ACTION_SKATE:
    case ACTION_SPRINT:
        if (player->follow) {
            if (!player->follow_disabled) {
                velocity = player->follow->velocity;
                z = velocity.z;
                angle = game_angle(-velocity.x, -z);
                if (ABS(angle_delta(angle, player->follow_angle)) <
                    player->settings->follow_angle_limit) {
                    delta.x = player->follow->position.x +
                              player->follow->offset.x - player->position.x;
                    delta.y = player->follow->position.y +
                              player->follow->offset.y - player->position.y;
                    delta.z = player->follow->position.z +
                              player->follow->offset.z - player->position.z;
                    if (njScalor(&delta) < FOLLOW_REACH) {
                        player->collision_offset.x += delta.x * FOLLOW_PULL;
                        player->collision_offset.y += delta.y * FOLLOW_PULL;
                        player->collision_offset.z += delta.z * FOLLOW_PULL;
                        player->angle = approach_angle(player->angle, angle,
                                                       FOLLOW_TURN_STEP);
                        y = velocity.y;
                        player->speed =
                            game_sqrt(velocity.x * velocity.x + y * y + z * z);
                        player->follow_angle = angle;
                        player->follow_position = player->follow->position;
                        return 1;
                    }
                    *too_far = 1;
                }
            }
        } else {
            player->follow_disabled = 0;
        }
    }
    player->follow_angle = player->angle;
    return 0;
}
