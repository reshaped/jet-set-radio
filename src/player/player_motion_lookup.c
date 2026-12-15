#include "timing.h"
#include "player/player_movement.h"
#include "player/player_pose.h"
#include "player/player.h"

int player_motion_clamp(int index)
{
    return player_motion_choices[index].clamp;
}

unsigned player_motion_flags(int index)
{
    return player_motion_choices[index].flags;
}

float player_motion_ticks(Player *player, int index)
{
    return player_motion(player, index)->frames * (1.0F / MOTION_STEP);
}

int player_motion_yaw_offset(Player *player)
{
    return 0;
}

int player_staggered_back(Player *player)
{
    return (player_action(player, player->motion)->flags &
            ACTION_STAGGER_BACK) != 0;
}

int random_grind_group(Player *player)
{
    return player_random(player, GRIND_GROUP_COUNT);
}

int grind_action_base(Player *player)
{
    return player_action_bases[player->grind_group];
}

int random_air_action(Player *player)
{
    int index = player_random(player, 2);

    score_air(player, index);
    return air_action_ids[index];
}

int random_surface_trick(Player *player)
{
    int index = player_random(player, 2);

    score_surface_trick(player, index);
    return surface_air_action_ids[index];
}

int random_double_air(Player *player)
{
    int index = player_random(player, 2);

    score_double_air(player, index);
    return double_air_action_ids[index];
}
