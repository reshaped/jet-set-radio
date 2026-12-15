#include "player/contact_tags.h"
#include "player/player_contact_motion.h"
#pragma opt_common_subs off

int player_ground_state(Player *player)
{
    int result;

    if (has_contact_tag(player->primary_tag, hit_tag_10)) {
        result = test_player_ground(player, contact_tags_no_53_54);
    } else if (has_contact_tag(player->primary_tag, hit_tags_53_54)) {
        result = test_player_ground(player, contact_tags_no_10);
    } else {
        result = test_player_ground(player, contact_tags);
    }
    player_apply_position_delta(player);
    return result;
}

int player_air_state(Player *player)
{
    int result = test_player_air(player, all_contact_tags);
    player_apply_position_delta(player);
    return result;
}

int player_grind_state(Player *player)
{
    int result = test_player_ground(player, all_contact_tags_no_12);
    player_apply_position_delta(player);
    return result;
}

int player_wall_state(Player *player)
{
    int result = test_player_wall(player);
    player_apply_position_delta(player);
    return result;
}

void player_apply_hit_state(Player *player)
{
    test_player_hit(player);
    player_apply_position_delta(player);
}

int player_hit_state(Player *player)
{
    int result = test_player_hit(player);
    player_apply_position_delta(player);
    return result;
}

void player_update_ground(Player *player)
{
    if (has_contact_tag(player->primary_tag, ground_alt_bounds_tags)) {
        register_player_ground(player,
                               &player->stats->bounds[BOUNDS_GROUND_ALT]);
    } else {
        register_player_ground(player, &player->stats->bounds[BOUNDS_GROUND]);
    }
    update_player_spray_target(player);
}

void player_update_air(Player *player, int vertical_step)
{
    if (player->surface_jump) {
        register_player_surface_jump(player,
                                     &player->stats->bounds[BOUNDS_AIR]);
    } else {
        register_player_air(player, &player->stats->bounds[BOUNDS_AIR],
                            vertical_step);
    }
    update_player_spray_target(player);
    register_player_probe(&player->position, &player->respawn);
}

void player_update_grind(Player *player, int reset_contact_points)
{
    register_player_grind(player, &player->stats->bounds[BOUNDS_GRIND],
                          reset_contact_points);
    update_player_spray_target(player);
}

void player_update_wall(Player *player)
{
    register_player_wall(player, &player->stats->bounds[BOUNDS_WALL]);
    update_player_spray_target(player);
}
