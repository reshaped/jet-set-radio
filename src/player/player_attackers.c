#include "player/player.h"

int count_player_attackers(Player *player)
{
    int count = 0;
    int i;
    for (i = 0; i < 3L; ++i) {
        if (player->attackers[i]) {
            ++count;
        }
    }
    return count;
}
