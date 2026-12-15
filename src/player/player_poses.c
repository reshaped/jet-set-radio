#include "player/player_pose.h"
#include "player/player.h"
#include "motion/allocate.h"
#include "motion/mix.h"
#include "task/pool.h"

#pragma opt_common_subs off

void allocate_player_poses(Player *player)
{
    player->current_pose = allocate_motion(
        player->model, player_motion(player, CLIP_INITIAL_POSE), 1);
    player->action_pose = allocate_motion(
        player->model, player_motion(player, CLIP_INITIAL_POSE), 1);
    player->previous_pose = allocate_motion(
        player->model, player_motion(player, CLIP_INITIAL_POSE), 1);
    player->overlay_pose = allocate_motion(
        player->model, player_motion(player, CLIP_INITIAL_POSE), 1);
    player->extra_poses[0] = allocate_motion(
        player->model, player_motion(player, CLIP_INITIAL_POSE), 1);
    player->extra_poses[1] = allocate_motion(
        player->model, player_motion(player, CLIP_INITIAL_POSE), 1);
    player->extra_poses[2] = allocate_motion(
        player->model, player_motion(player, CLIP_INITIAL_POSE), 1);
    player->extra_poses[3] = allocate_motion(
        player->model, player_motion(player, CLIP_INITIAL_POSE), 1);

    copy_motion_frame(player->model, player->action_pose, 0,
                      player_motion(player, CLIP_INITIAL_POSE), 0);
    copy_motion_frame(player->model, player->previous_pose, 0,
                      player_motion(player, CLIP_INITIAL_POSE), 0);
    copy_motion_frame(player->model, player->current_pose, 0,
                      player_motion(player, CLIP_INITIAL_POSE), 0);
}

void free_player_poses(Player *player)
{
    syFree(player->current_pose);
    syFree(player->action_pose);
    syFree(player->previous_pose);
    syFree(player->overlay_pose);
    syFree(player->extra_poses[0]);
    syFree(player->extra_poses[1]);
    syFree(player->extra_poses[2]);
    syFree(player->extra_poses[3]);
}
