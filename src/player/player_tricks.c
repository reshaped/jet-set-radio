#include "player/player_movement.h"
#include "hud/tricks.h"
#include "player/player.h"

/* entries 0 and 1 of an air list are score_air's. score_surface_trick and
 * score_double_air both take entries 2 and 3. every caller passes an index
 * of 0 or 1 */
enum { SECOND_AIR_PAIR = 2 };

void score_grind(Player *player, int index)
{
    if (player->alternate_tricks) {
        if (player->grind_stance) {
            award_trick(player, player->alternate_grinds[index], TRICK_GRIND);
        } else {
            award_trick(player, player->alternate_grinds[index],
                        TRICK_GRIND_ALT);
        }
    } else {
        if (player->grind_stance) {
            award_trick(player, player->grinds[index], TRICK_GRIND);
        } else {
            award_trick(player, player->grinds[index], TRICK_GRIND_ALT);
        }
    }
}

void score_air(Player *player, int index)
{
    if (player->alternate_tricks) {
        award_trick(player, player->alternate_air[index], TRICK_AIR);
    } else {
        award_trick(player, player->air[index], TRICK_AIR);
    }
}

void score_surface_trick(Player *player, int index)
{
    if (player->alternate_tricks) {
        award_trick(player, player->alternate_air[index + SECOND_AIR_PAIR],
                    TRICK_AIR);
    } else {
        award_trick(player, player->air[index + SECOND_AIR_PAIR], TRICK_AIR);
    }
}

void score_double_air(Player *player, int index)
{
    if (player->alternate_tricks) {
        award_trick(player, player->alternate_air[index + SECOND_AIR_PAIR],
                    TRICK_DOUBLE_AIR);
    } else {
        award_trick(player, player->air[index + SECOND_AIR_PAIR],
                    TRICK_DOUBLE_AIR);
    }
}

void score_wall_ride(Player *player)
{
    award_trick(player, 0, TRICK_WALL_RIDE);
}

void score_spin(Player *player)
{
    award_trick(player, 0, TRICK_SPIN);
}

void score_turn(Player *player)
{
    award_trick(player, 0, TRICK_TURN);
}
