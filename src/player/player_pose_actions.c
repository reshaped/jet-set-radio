#include "player/player_pose.h"

#pragma opt_common_subs off

void start_player_overlay(Player *player, int motion, int ticks)
{
    player->overlay_motion = motion;
    player->overlay_ticks = ticks;
    player->overlay_frame = 0;
    player->overlay_weight = 0;
}

void clear_player_overlay(Player *player, int force)
{
    if (player->overlay_ticks > 0 &&
        (force || player->overlay_motion == CLIP_HIT_TRAIL)) {
        player->overlay_motion = 0;
        player->overlay_ticks = 0;
        player->overlay_frame = 0;
        player->overlay_weight = 0;
    }
}

void step_action_pose(Player *player)
{
    int id = player_action(player, player->motion)->motion;

    advance_action(player, id);
    copy_action(player, id);
    player->action_motion = id;
    player->action_motion_flags = 0;
}
