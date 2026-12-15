#ifndef JGR_ENEMY_SOUND_SLOTS_H
#define JGR_ENEMY_SOUND_SLOTS_H

#include "motion/vec3.h"

#define ENEMY_GROUP_NEAR_DISTANCE 200.0F
#define ENEMY_AUDIBLE_DISTANCE 500.0F

/* a slot is one sound that many enemies may offer. each tick it plays at the
 * offer nearest the camera */
enum EnemySoundSlot {
    ENEMY_SOUND_MEMBER,
    ENEMY_SOUND_24_FLIGHT,
    ENEMY_SOUND_TRIO,
    ENEMY_SOUND_20_ENGINE,
    ENEMY_SOUND_26_ENGINE,
    ENEMY_SOUND_22_ENGINE,
    ENEMY_SOUND_18_FLIGHT,
    ENEMY_SOUND_CHAIN,
    ENEMY_SOUND_16_TRAIL,
    ENEMY_SOUND_18_CONTACT,
    ENEMY_SOUND_34_TRAIL,
    ENEMY_SOUND_36_CHARGE,
    ENEMY_SOUND_36_WAVE,
    ENEMY_SOUND_SLOTS
};

/* each slot's code for play_enemy_sound, but ENEMY_SOUND_TRIO's, which is a
 * sample of BANK_RIVAL */
extern int enemy_sound_codes[ENEMY_SOUND_SLOTS];

/* offer count enemies at position to this tick's movement loop. groups within
 * ENEMY_GROUP_NEAR_DISTANCE of the camera add their counts, and the loop plays
 * at the nearest of them. with none that near, the loop takes the count and
 * place of the nearest group within ENEMY_AUDIBLE_DISTANCE */
void offer_enemy_group_sound(Vec3 *position, int count);
/* offer position for slot's sound this tick. the sound plays at the offer
 * nearest the camera within ENEMY_AUDIBLE_DISTANCE, and stops in a tick without
 * one. slot must be below ENEMY_SOUND_SLOTS */
void offer_enemy_sound(Vec3 *position, int slot);

#endif
