#include "player/player.h"

#pragma opt_loop_invariants off
#pragma opt_strength_reduction off

/* set the caller's total to 1 + 2 + ... + count, two terms a pass while more
 * than two are left. i is the caller's too */
#define SUM_UP_TO(count)                                                       \
    do {                                                                       \
        unsigned limit;                                                        \
        total = 0;                                                             \
        i = 0;                                                                 \
        if (i < (count)) {                                                     \
            limit = (count) - 2;                                               \
            if ((count) > 2) {                                                 \
                do {                                                           \
                    total += i + 1;                                            \
                    i += 2;                                                    \
                    total += i;                                                \
                } while (i < limit);                                           \
            }                                                                  \
            while (i < (count))                                                \
                total += ++i;                                                  \
        }                                                                      \
    } while (0)

/* rise_gravity is height over 1 + 2 + ... + rise, and vertical_speed is rise
 * times it. a speed that loses rise_gravity each tick from there sums to
 * height over rise ticks. gravity is height over 1 + 2 + ... + fall */
void player_set_jump(Player *player, float height, unsigned rise, unsigned fall)
{
    unsigned i, total;

    SUM_UP_TO(rise);
#ifdef NONMATCHING
    /* the port takes 0 where a count of 0 ticks would divide by 0 */
    player->rise_gravity = total ? height / total : 0.0F;
    player->vertical_speed = player->rise_gravity * rise;

    SUM_UP_TO(fall);
    player->gravity = total ? height / total : 0.0F;
#else
    player->rise_gravity = height / total;
    player->vertical_speed = player->rise_gravity * rise;

    SUM_UP_TO(fall);
    player->gravity = height / total;
#endif
}

void player_set_fall(Player *player, float unused_height, unsigned ticks)
{
    unsigned i, total;

    SUM_UP_TO(ticks);
#ifdef NONMATCHING
    player->gravity = total ? player->stats->jump_height / total : 0.0F;
#else
    player->gravity = player->stats->jump_height / total;
#endif
    player->vertical_speed = 0;
}
