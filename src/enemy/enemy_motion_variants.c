#include "enemy/enemy_resources.h"

/* rebase_police, rebase_riot_police and rebase_fire_squad fill these in turn.
 * each copies its bank's motion table whole, then replaces a few entries */
Motion *police_vehicle_motions[37];
Motion *riot_police_vehicle_motions[36];
Motion *fire_squad_fast_motions[35];
