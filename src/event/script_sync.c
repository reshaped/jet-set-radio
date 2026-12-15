#include "motion/math.h"
#include "event/script_player.h"
#include "player/player_spawn.h"
#include "motion/mix.h"
#include "camera/view_commands.h"

void place_player_in_pose(Vec3 *position, Angles *rotation, Motion *motion,
                          float frame, float speed)
{
    Vec3 axis, world;
    PlayerSpawn spawn;
    PlayerSetup setup;
    Player *player = (Player *)find_task(TASK_PLAYER);
    int pitch, yaw, roll;
    if (player) {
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

        spawn.character = player->character;
        spawn.speed = speed;
        spawn.position = *position;
        spawn.rotation.x = pitch;
        spawn.rotation.y = yaw;
        spawn.rotation.z = roll;
        setup.spawn = &spawn;
        setup.task_id = TASK_PLAYER;
        copy_motion_frame(player->model, player->current_pose, 0, motion,
                          frame);
        player_apply_spawn(&setup, 1);
        player->stage_view = 0;
#ifndef NONMATCHING
    } else {
        for (;;) {
        }
#endif
    }
}

void set_script_player_view(Camera *camera)
{
    set_player_view((ViewParams *)camera);
}
