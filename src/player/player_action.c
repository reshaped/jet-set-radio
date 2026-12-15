#include "player/player.h"

PlayerAction *player_action(Player *player, int action)
{
    if (player->alternate_tricks) {
        return &player_actions[action].alternate;
    }
    return &player_actions[action].normal;
}

#ifdef __MWERKS__
static inline int alternate_motion(unsigned offset)
{
    return *(int *)((char *)&player_motion_choices[0].alternate + offset);
}
#endif

Motion *player_motion(Player *player, int clip)
{
    if (player->health < player->stats->health_step) {
#ifdef __MWERKS__
        /* the original reads alternate twice, once to test it and once to
         * index motion_table. the port reads it once */
        unsigned offset = clip * sizeof(PlayerMotion);
        if (alternate_motion(offset) >= 0) {
            return player->motion_table[alternate_motion(offset)];
        }
#else
        int alternate = player_motion_choices[clip].alternate;
        if (alternate >= 0) {
            return player->motion_table[alternate];
        }
#endif
    }
    return player->motion_table[player_motion_choices[clip].normal];
}
