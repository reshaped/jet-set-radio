#include "player/player_motion.h"

PlayerMotion player_motion_choices[CLIP_COUNT] = {
#include "content/player_motion_choices.inc"
};

PlayerActionPair player_actions[ACTION_COUNT] = {
#include "content/player_actions.inc"
};

int air_action_ids[2] = {ACTION_AIR_TRICK_A, ACTION_AIR_TRICK_B};
int surface_air_action_ids[2] = {ACTION_SURFACE_TRICK_A,
                                 ACTION_SURFACE_TRICK_B};
int double_air_action_ids[2] = {ACTION_DOUBLE_AIR_A, ACTION_DOUBLE_AIR_B};
int player_action_bases[] = {ACTION_GRIND_A, ACTION_GRIND_B, ACTION_GRIND_C,
                             ACTION_GRIND_D, ACTION_GRIND_E, ACTION_GRIND_F};
