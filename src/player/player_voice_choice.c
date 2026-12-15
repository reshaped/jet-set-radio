#include "timing.h"
#include "player/player_sound.h"
#include "player/player.h"

void play_player_stagger_voice(Player *player)
{
    if (player_random(player, 2)) {
        queue_player_voice(player, 5);
    } else {
        queue_player_voice(player, 6);
    }
}

void play_player_bump_voice(Player *player)
{
    if (player_random(player, 2)) {
        queue_player_voice(player, 5);
    } else {
        queue_player_voice(player, 6);
    }
}

/* count the ticks of a grind in voice_timer, which enter_grind clears. on
 * the tick it reaches one second, player_random picks voice 0, voice 1 or
 * no voice */
void player_timed_voice(Player *player)
{
    ++player->voice_timer;
    if (player->voice_timer == GAME_TICKS_PER_SECOND) {
        switch (player_random(player, 3)) {
        case 0:
            queue_player_voice(player, 0);
            break;
        case 1:
            queue_player_voice(player, 1);
            break;
        }
    }
}
