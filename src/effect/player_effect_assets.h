#ifndef JGR_EFFECT_PLAYER_EFFECT_ASSETS_H
#define JGR_EFFECT_PLAYER_EFFECT_ASSETS_H

#include "motion/motion.h"

/* an effect's index in player_effect_models and player_effect_motions */
enum PlayerEffectAsset {
    EFFECT_SPRAY = 0,
    EFFECT_ATTACHED_HIT = 1,
    EFFECT_MARKER_XL = 3,
    EFFECT_MARKER_LARGE = 4,
    EFFECT_MARKER_SMALL = 5,
    EFFECT_SKATE_TRAIL = 6,
    EFFECT_SKATE_SPARK = 7,
    EFFECT_SPRAY_PICKUP = 10,
    EFFECT_MARKER_ICON = 14,
    EFFECT_BILLBOARD_HIT = 15,
    EFFECT_HIT_SEQUENCE = 16,
    EFFECT_LARGE_HEALTH = 18,
    EFFECT_WAKE = 38,
    EFFECT_SMALL_HEALTH = 40,
    PLAYER_EFFECT_COUNT = 41
};

/* kinds 0 and 1 emit a spray can, and kinds 2 and 3 a health pickup. an
 * even kind emits variant 0 and an odd kind variant 1. any other kind emits
 * nothing */
void emit_stage_effect(Vec3 *position, int kind);

/* the effects' models and motions, in PLAYER.AFS member 16. a model without
 * a motion has a null entry in player_effect_motions */
extern Model *player_effect_models[PLAYER_EFFECT_COUNT];
extern Motion *player_effect_motions[PLAYER_EFFECT_COUNT];

#endif
