/* both tables are indexed by enemy type. a type needs an entry in
 * enemy_effect_motions to play: the original reads through a null one */
#include "enemy/enemy_resources.h"
#include "motion/motion.h"
#include "effect/effect_code.h"

Motion **enemy_effect_motions[ENEMY_EFFECT_TYPES] = {
    &police_motions[20],
    &riot_police_motions[3],
    &dog_motions[3],
    &killer_motions[3],
    &riot_police_vehicle_motions[3],
    &bomb_motions[3],
    &karate_motions[3],
    &parachutist_motions[3],
    &rocket_motions[15],
    &fire_squad_motions[3],
    &tank_motions[18],
    0,
    0,
    &helicopter_motions[1],
    0,
    &alternate_helicopter_motions[1],
    0,
    &onishima_motions[3],
    0,
    0,
    0,
    0,
    0,
    &bomb_motions[3],
    &rocket_motions[15],
    &fire_squad_motions[3]};

int enemy_effect_sounds[ENEMY_EFFECT_TYPES] = {PACK_EFFECT(0, 14),
                                               PACK_EFFECT(1, 15),
                                               PACK_EFFECT(-1, 9),
                                               PACK_EFFECT(3, 10),
                                               PACK_EFFECT(1, 15),
                                               PACK_EFFECT(5, 11),
                                               -1,
                                               PACK_EFFECT(7, 15),
                                               PACK_EFFECT(-1, 18),
                                               PACK_EFFECT(9, 4),
                                               PACK_EFFECT(-1, 13),
                                               -1,
                                               -1,
                                               PACK_EFFECT(-1, 12),
                                               -1,
                                               PACK_EFFECT(-1, 12),
                                               -1,
                                               PACK_EFFECT(17, 3),
                                               -1,
                                               -1,
                                               -1,
                                               PACK_EFFECT(21, 8),
                                               -1,
                                               PACK_EFFECT(5, 5),
                                               PACK_EFFECT(-1, 18),
                                               PACK_EFFECT(9, 4)};

/* on joint 6: the attachment's origin, then the point it faces away from */
static Vec3 effect_offsets[2] = {{0, -1.0528F, -2.3415F},
                                 {0, 11.0858F, -0.5046F}};

static JointPoints effect_points[] = {
    {6, 2, effect_offsets, enemy_effect_positions}, {-1}};

JointPoints *enemy_effect_targets = effect_points;
