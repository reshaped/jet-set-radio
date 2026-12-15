#pragma opt_propagation off
#include "player/player.h"

int player_random(Player *player, unsigned range)
{
    /* speed_bits is Player.speed's float bits, sign included */
    unsigned sum = player->speed_bits + player->spawn_ticks;
#ifdef NONMATCHING
    unsigned seed = (unsigned)player->random_seed;
    unsigned value = seed + sum;
    player->random_seed = (int)(seed * 259U);
    /* the port takes 0 where a range of 0 would divide by 0 */
    if (!range) {
        return 0;
    }
    return (int)(value % range);
#else
    int seed = player->random_seed;
    unsigned value = seed + sum;
    player->random_seed = seed * 259;
    return value % range;
#endif
}
