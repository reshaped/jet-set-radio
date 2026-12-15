#include "player/player.h"
#include "player/player_spawn.h"
#include "motion/math.h"
#include "player/player_input.h"
#include "camera/view_commands.h"

void place_player(Vec3 *position, Angles *rotation, int stop)
{
    Vec3 axis, world;
    PlayerSpawn spawn;
    PlayerSetup setup;
    float speed;
    Player *player = (Player *)find_task(TASK_PLAYER);
    int pitch, yaw, roll;

    if (player) {
        if (rotation) {
            /* the pitch and roll come from where rotation turns the y axis.
             * the yaw comes from where it turns the z axis */
            axis.x = 0.0F;
            axis.y = 1.0F;
            axis.z = 0.0F;
            njPushMatrixEx();
            njRotateEx(rotation, 0);
            transform_vector(&axis, &world);
            njPopMatrixEx();
            pitch = -game_angle(-world.z, world.y);
            roll = game_angle(-world.x,
                              game_sqrt(world.y * world.y + world.z * world.z));

            axis.x = 0.0F;
            axis.y = 0.0F;
            axis.z = 1.0F;
            njPushMatrixEx();
            njRotateEx(rotation, 0);
            transform_vector(&axis, &world);
            njPopMatrixEx();
            yaw = game_angle(-world.x, -world.z);
        } else {
            pitch = player->angle_x;
            yaw = player->angle;
            roll = player->angle_z;
        }
        if (stop) {
            speed = 0;
        } else {
            speed = player->speed;
        }
        spawn.character = player->character;
        spawn.speed = speed;
        spawn.position = *position;
        spawn.rotation.x = pitch;
        spawn.rotation.y = yaw;
        spawn.rotation.z = roll;
        setup.spawn = &spawn;
        setup.task_id = TASK_PLAYER;
        player_apply_spawn(&setup, 1);
#ifndef NONMATCHING
    } else {
        for (;;) {
        }
#endif
    }
}

void player_set_spawn_position(Player *player, PlayerSpawn *spawn)
{
    player->position = spawn->position;
    player->angle_x = spawn->rotation.x;
    player->angle = spawn->rotation.y;
    player->angle_z = spawn->rotation.z;
    player->body_angles.x = spawn->rotation.x;
    player->body_angles.y = spawn->rotation.y;
    player->body_angles.z = spawn->rotation.z;
    player->speed = spawn->speed;
    player->contact_points[0] = spawn->position;
    player->contact_points[0].y += SPAWN_CONTACT_HEIGHT;
    player->contact_points[1] = spawn->position;
    player->contact_points[1].y += SPAWN_CONTACT_HEIGHT;
    player->contact_points[2] = spawn->position;
    player->contact_points[2].y += SPAWN_CONTACT_HEIGHT;
    player->wall_height = spawn->position.y;
}

void player_wait_for_resume(Player *player)
{
    if (player->flags & PLAYER_WAIT_FOR_INPUT) {
        if (INPUT(player->task.parent)->active) {
            player_resume(player, RESUME_RESET_IDLE);
        } else if (player->motion_done) {
            player->motion_frame = 0.0F;
        }
    } else if (!player->stage_view) {
        player_resume(player, RESUME_RESET_IDLE);
    }
}
