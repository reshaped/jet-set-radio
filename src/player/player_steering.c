#include "player/player_movement.h"
#include "motion/angles.h"
#include "player/player.h"

/* how near the heading a stick sample must point, either way, to count as
 * forward in player_quick_turn */
enum { QUICK_TURN_SECTOR = ANGLE_FULL_TURN / 6 };

/* player_lean leans into a turn past LEAN_TURN either way, and otherwise eases
 * Player.lean back to 0 */
enum { LEAN_TURN = 5 * ANGLE_FULL_TURN / 360 };

/* Player.lean's step a tick, which sums to the same each second at either
 * tick rate */
#ifdef JGR_PAL50
#define LEAN_STEP 0.12012012F
#else
#define LEAN_STEP 0.1001001F
#endif

void player_lean(Player *player, int turn, float amount)
{
    if (amount > 1) {
        amount = 1;
    }
    if (turn > LEAN_TURN) {
        player->lean += LEAN_STEP;
        if (player->lean >= amount) {
            player->lean = amount;
        }
    } else if (turn < -LEAN_TURN) {
        player->lean -= LEAN_STEP;
        if (player->lean <= -amount) {
            player->lean = -amount;
        }
    } else if (player->lean > 0) {
        player->lean -= LEAN_STEP;
        if (player->lean < 0) {
            player->lean = 0;
        }
    } else if (player->lean < 0) {
        player->lean += LEAN_STEP;
        if (player->lean > 0) {
            player->lean = 0;
        }
    } else {
        player->lean = 0;
    }
}

#define RESET_STICK(i)                                                         \
    player->stick_lengths[i] = player->stick_lengths[0];                       \
    player->stick_angles[i] = player->stick_angles[0]

void reset_player_stick_history(Player *player)
{
    RESET_STICK(1);
    RESET_STICK(2);
    RESET_STICK(3);
    RESET_STICK(4);
    RESET_STICK(5);
    RESET_STICK(6);
#if STICK_HISTORY == 9
    RESET_STICK(7);
    RESET_STICK(8);
#endif
}

#undef RESET_STICK

#pragma opt_common_subs off
#define ABS_ANGLE(delta) ((delta) < 0 ? -(delta) : (delta))
#define TURN(i) ABS_ANGLE(angle_delta(player->angle, player->stick_angles[i]))

int player_quick_turn(Player *player)
{
    unsigned i, j;
    if (player->stick_lengths[0] > STICK_HALF && TURN(0) < QUICK_TURN_SECTOR) {
        for (i = 1; i < STICK_HISTORY; ++i) {
            if (!(player->stick_lengths[i] > STICK_HALF &&
                  TURN(i) < QUICK_TURN_SECTOR)) {
                break;
            }
        }
        if (i < 3) {
            for (i = 1; i < STICK_HISTORY; ++i) {
                if (player->stick_lengths[i] > STICK_HALF &&
                    TURN(i) > player->stats->turn_angle) {
                    for (j = i; j < STICK_HISTORY; ++j) {
                        if (player->stick_lengths[j] > STICK_HALF &&
                            TURN(j) < QUICK_TURN_SECTOR) {
                            return 1;
                        }
                    }
                }
            }
        }
    }
    return 0;
}

int player_turning(Player *player)
{
    if (player->stick_lengths[0] > STICK_AT_REST &&
        TURN(0) > player->stats->turn_angle) {
        return 1;
    }
    return 0;
}

#pragma opt_common_subs on

int player_stick_released(Player *player)
{
    if (player->stick_lengths[0] <= STICK_DEAD_ZONE &&
        (player->stick_lengths[1] > STICK_HALF ||
         player->stick_lengths[2] > STICK_HALF)) {
        return 1;
    }
    return 0;
}

int player_stick_turn(Player *player)
{
    int angle = player_stick_angle(player->task.parent);
    return angle_delta(angle_delta(angle, player->view->angle), player->angle);
}
