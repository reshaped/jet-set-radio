#ifndef JGR_PART_EFFECT_H
#define JGR_PART_EFFECT_H

#include "enemy/tank/part.h"
#include "enemy/enemy_history_effect.h"

/* turn part toward a sample of the skater's position history, history_delay
 * samples old. once the delay reaches PLAYER_HISTORY, the sample is the
 * oldest */
void turn_tank_part(TankPart *part);

/* call create_enemy_beam_effect from part's joint toward
 * enemy_player_history's newest sample. the original's arm pushes result onto
 * the stack itself, as the fifth argument. restore pops it after the call */
#ifdef __MWERKS__
#define PART_EFFECT(part, mode, result, restore)                               \
    do {                                                                       \
        unsigned index = enemy_history_index;                                  \
        push_result(result);                                                   \
        effect_call()(&(part)->joint, BEAM_SAMPLE(index), mode, ENEMY_TANK);   \
        restore();                                                             \
    } while (0)
#else
#define PART_EFFECT(part, mode, result, restore)                               \
    create_enemy_beam_effect(&(part)->joint,                                   \
                             &enemy_player_history[enemy_history_index], mode, \
                             ENEMY_TANK, result)
#endif

#endif
