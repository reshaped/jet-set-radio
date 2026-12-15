#include "event/script_player.h"

void change_player_accessory(int index)
{
    ScriptPlayer *player = script_player;
    if (player) {
        player->accessory = index;
        set_player_accessory(player, player->accessory);
        if (index == 1) {
            player->extra_frame = 130.0F;
        } else {
            player->extra_frame = 0.0F;
        }
    }
}
