#include "player/player_movement.h"
#include "player/player.h"

void player_adjust_air_speed(Player *player)
{
    float length;

    player->speed *= player->stats->air_speed_scale;
    if (player->speed > player->stats->air_speed_limit) {
        player->speed = player->stats->air_speed_limit;
    }
    if (player->speed < -player->stats->air_speed_limit) {
        player->speed = -player->stats->air_speed_limit;
    }

    length = player_stick_length(player->task.parent);
    if (player->speed < player->stats->air_min_speed && length > 0.2F) {
        player->speed += player->stats->air_min_speed;
        if (player->speed > player->stats->air_min_speed) {
            player->speed = player->stats->air_min_speed;
        }
    }
}

void player_jump_turn(Player *player)
{
    if (player_stick_length(player->task.parent) > 0.5F) {
        int turn =
            player_stick_turn(player) * player->settings->jump_turn_scale;
        if ((turn < 0 ? -turn : turn) < player->settings->jump_turn_limit) {
            if (turn > player->settings->jump_turn_step) {
                player->angle -= player->settings->jump_turn_step;
            } else if (turn < -player->settings->jump_turn_step) {
                player->angle += player->settings->jump_turn_step;
            } else {
                player->angle -= turn;
            }
        }
    }
}

void player_grind_turn(Player *player)
{
    if (player_stick_length(player->task.parent) > 0.5F) {
        int turn =
            player_stick_turn(player) * player->settings->grind_turn_scale;
        if ((turn < 0 ? -turn : turn) < player->settings->grind_turn_limit) {
            if (turn > player->settings->grind_turn_step) {
                player->angle -= player->settings->grind_turn_step;
            } else if (turn < -player->settings->grind_turn_step) {
                player->angle += player->settings->grind_turn_step;
            } else {
                player->angle -= turn;
            }
        }
    }
}

void player_wall_turn(Player *player)
{
    if (player_stick_length(player->task.parent) > 0.5F) {
        int turn =
            player_stick_turn(player) * player->settings->wall_turn_scale;
        if (player->wall_side) {
            if (turn < 0) {
                turn = 0;
            }
        } else if (turn > 0) {
            turn = 0;
        }
        if ((turn < 0 ? -turn : turn) < player->settings->wall_turn_limit) {
            if (turn > player->settings->wall_turn_step) {
                player->angle -= player->settings->wall_turn_step;
            } else if (turn < -player->settings->wall_turn_step) {
                player->angle += player->settings->wall_turn_step;
            } else {
                player->angle -= turn;
            }
        }
    }
}
