#include "player/player_contact_motion.h"
#include "player/player_movement.h"
#include "player/player_hits.h"
#include "player/player.h"

void set_player_air_state(Player *player, int takeoff)
{
    player->state = PLAYER_STATE_AIR;
    player_apply_state_flags(player, player_state_flags[takeoff]);
    reset_player_stick_history(player);
}

void update_player_air(Player *player)
{
    int slot;
    float strength;
    int hit;
    int action = player_air_state(player);

    if (player->respawn) {
        player_start_respawn(player);
        return;
    }
    if (player->jump_held) {
        player->jump_held =
            player_button_held(player->task.parent, PLAYER_BUTTON_A);
    }
    hit = check_player_hit(player, &slot, &strength, 1);
    if (player_air_hit_handlers[hit] &&
        player_air_hit_handlers[hit](player, slot, strength)) {
        return;
    }

    try_player_spray(player);
    if (player_air_actions[action]) {
        player_air_actions[action](player, action);
    }
}
