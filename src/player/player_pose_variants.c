#include "player/player_pose.h"

#pragma opt_common_subs off

void step_stance_pose(Player *player)
{
    if (player->alternate_tricks) {
        copy_action(player, CLIP_STANCE_ALT);
        advance_action(player, CLIP_STANCE_ALT);
    } else {
        copy_action(player, CLIP_STANCE);
        advance_action(player, CLIP_STANCE);
    }
    player->action_motion_flags = 0;
}

void step_coast_steep_pose(Player *player)
{
    if (player->alternate_tricks) {
        advance_action(player, CLIP_COAST_ALT);
        copy_action(player, CLIP_COAST_ALT);
    } else {
        advance_action(player, CLIP_COAST_STEEP);
        copy_action(player, CLIP_COAST_STEEP);
    }
    player->action_motion_flags = 0;
}
