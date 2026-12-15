#ifndef JGR_EFFECT_CODE_H
#define JGR_EFFECT_CODE_H

/* an enemy sound code, as play_enemy_sound takes it. group fills the high
 * half and index the low half, which index must fit. a negative code plays
 * its sample from bank 15, so PACK_EFFECT(-1, 9) plays sample 9 of bank 15 */
#define PACK_EFFECT(group, index) ((int)(((unsigned)(group) << 16) | (index)))

#endif
