#include "player/player_hits.h"

/* each approach's three entries play the hit, the bump left and the bump
 * right as overlays. rows 0 to 3 hold the ground's, and rows 4 to 7 the
 * air's */
#define PLAY_GROUND                                                            \
    play_ground_hit, play_ground_bump_left, play_ground_bump_right
#define PLAY_AIR play_air_hit, play_air_bump_left, play_air_bump_right
#pragma aligndata8(play_hit_reactions_0)
Reaction play_hit_reactions_0[REACTION_SLOT_COUNT] = {PLAY_GROUND, PLAY_GROUND,
                                                      PLAY_GROUND, PLAY_GROUND};
Reaction play_hit_reactions_1[REACTION_SLOT_COUNT] = {PLAY_GROUND, PLAY_GROUND,
                                                      PLAY_GROUND, PLAY_GROUND};
Reaction play_hit_reactions_2[REACTION_SLOT_COUNT] = {PLAY_GROUND, PLAY_GROUND,
                                                      PLAY_GROUND, PLAY_GROUND};
Reaction play_hit_reactions_3[REACTION_SLOT_COUNT] = {PLAY_GROUND, PLAY_GROUND,
                                                      PLAY_GROUND, PLAY_GROUND};
Reaction play_hit_reactions_4[REACTION_SLOT_COUNT] = {PLAY_AIR, PLAY_AIR,
                                                      PLAY_AIR, PLAY_AIR};
Reaction play_hit_reactions_5[REACTION_SLOT_COUNT] = {PLAY_AIR, PLAY_AIR,
                                                      PLAY_AIR, PLAY_AIR};
Reaction play_hit_reactions_6[REACTION_SLOT_COUNT] = {PLAY_AIR, PLAY_AIR,
                                                      PLAY_AIR, PLAY_AIR};
Reaction play_hit_reactions_7[REACTION_SLOT_COUNT] = {PLAY_AIR, PLAY_AIR,
                                                      PLAY_AIR, PLAY_AIR};

#define TRIPLE(action) action, action, action
#define BOTH(a, b) TRIPLE(a), TRIPLE(a), TRIPLE(b), TRIPLE(b)
Knockdown knockdown_reactions_0[REACTION_SLOT_COUNT] = {
    TRIPLE(knockdown_launch_back),    knockdown_slide_back_a,
    knockdown_slide_back_b,           knockdown_slide_back_b,
    TRIPLE(knockdown_launch_forward), knockdown_slide_forward_a,
    knockdown_slide_forward_b,        knockdown_slide_forward_b};
Knockdown knockdown_reactions_1[REACTION_SLOT_COUNT] = {
    TRIPLE(knockdown_air_launch_back), TRIPLE(knockdown_drop_back),
    TRIPLE(knockdown_air_launch_forward), TRIPLE(knockdown_drop_forward)};
Knockdown knockdown_reactions_2[REACTION_SLOT_COUNT] = {
    BOTH(knockdown_launch_back, knockdown_launch_forward)};
Knockdown knockdown_reactions_3[REACTION_SLOT_COUNT] = {
    BOTH(knockdown_launch_back, knockdown_launch_forward)};
Knockdown knockdown_reactions_4[REACTION_SLOT_COUNT] = {
    BOTH(knockdown_launch_back, knockdown_launch_forward)};
Knockdown knockdown_reactions_5[REACTION_SLOT_COUNT] = {
    BOTH(knockdown_air_launch_back, knockdown_air_launch_forward)};

#define SET_GROUND(first) first, set_ground_bump_left, set_ground_bump_left_alt
#define LAST_GROUND set_ground_hit, skip_ground_reaction, skip_ground_reaction
#define SKIP_GROUND TRIPLE(skip_ground_reaction)
Reaction ground_hit_reactions_0[REACTION_SLOT_COUNT] = {
    SET_GROUND(react_stagger_damage), SET_GROUND(react_stagger),
    SET_GROUND(set_ground_hit), LAST_GROUND};
Reaction ground_hit_reactions_1[REACTION_SLOT_COUNT] = {
    SET_GROUND(react_stagger), SKIP_GROUND, SKIP_GROUND, SKIP_GROUND};
Reaction ground_hit_reactions_2[REACTION_SLOT_COUNT] = {
    SET_GROUND(react_stagger_damage), SET_GROUND(react_stagger),
    SET_GROUND(set_ground_hit), LAST_GROUND};
Reaction ground_hit_reactions_3[REACTION_SLOT_COUNT] = {
    SET_GROUND(react_stagger), SET_GROUND(react_stagger), SKIP_GROUND,
    SKIP_GROUND};
Reaction ground_hit_reactions_4[REACTION_SLOT_COUNT] = {
    SET_GROUND(react_stagger), SET_GROUND(react_stagger),
    SET_GROUND(set_ground_hit), LAST_GROUND};
Reaction ground_hit_reactions_5[REACTION_SLOT_COUNT] = {
    SET_GROUND(react_stagger), SKIP_GROUND, SKIP_GROUND, SKIP_GROUND};
Reaction ground_hit_reactions_6[REACTION_SLOT_COUNT] = {
    SET_GROUND(react_stagger), SET_GROUND(react_stagger),
    SET_GROUND(set_ground_hit), LAST_GROUND};
Reaction ground_hit_reactions_7[REACTION_SLOT_COUNT] = {
    SET_GROUND(react_stagger), SET_GROUND(react_stagger), SKIP_GROUND,
    SKIP_GROUND};

#define SET_AIR set_air_hit, set_air_bump_left, set_air_bump_right
#define LAST_AIR skip_air_reaction, set_air_bump_left, set_air_bump_right
#define SKIP_AIR TRIPLE(skip_air_reaction)
Reaction air_hit_reactions_0[REACTION_SLOT_COUNT] = {SET_AIR, SET_AIR, LAST_AIR,
                                                     SKIP_AIR};
Reaction air_hit_reactions_1[REACTION_SLOT_COUNT] = {SET_AIR, SKIP_AIR,
                                                     SKIP_AIR, SKIP_AIR};
Reaction air_hit_reactions_2[REACTION_SLOT_COUNT] = {SET_AIR, SET_AIR, LAST_AIR,
                                                     SKIP_AIR};
Reaction air_hit_reactions_3[REACTION_SLOT_COUNT] = {SET_AIR, SET_AIR, SKIP_AIR,
                                                     SKIP_AIR};
Reaction air_hit_reactions_4[REACTION_SLOT_COUNT] = {SET_AIR, SET_AIR, LAST_AIR,
                                                     SKIP_AIR};
Reaction air_hit_reactions_5[REACTION_SLOT_COUNT] = {SET_AIR, SKIP_AIR,
                                                     SKIP_AIR, SKIP_AIR};
Reaction air_hit_reactions_6[REACTION_SLOT_COUNT] = {SET_AIR, SET_AIR, LAST_AIR,
                                                     SKIP_AIR};
Reaction air_hit_reactions_7[REACTION_SLOT_COUNT] = {SET_AIR, SET_AIR, SKIP_AIR,
                                                     SKIP_AIR};

HitHandler player_hit_handlers[PLAYER_HIT_COUNT + 1] = {
    0,
    player_ground_hit_secondary,
    player_ground_hit_contact,
    player_ground_hit_contact,
    player_ground_hit_contact,
    player_ground_hit_heavy,
    player_ground_hit_sequence,
    player_ground_hit_blast,
    player_ground_hit_trail,
    player_ground_hit_knockdown,
    player_ground_hit_trio,
    0};
