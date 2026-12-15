#include "player/player_movement.h"
#include "player/player_hits.h"

#pragma aligndata8(player_resume_initializers)
PlayerMove player_resume_initializers[RESUME_COUNT] = {
    player_resume_reset_idle, player_resume_finish_idle,
    player_resume_land_hard,  player_resume_land_medium,
    player_resume_land_soft,  player_resume_bump_left,
    player_resume_bump_right, player_resume_reset_skate,
    player_resume_land_drop,  player_resume_land_brake};

HitHandler player_resume_hits[PLAYER_HIT_COUNT] = {0,
                                                   player_ground_hit_secondary,
                                                   player_ground_hit_contact,
                                                   player_ground_hit_contact,
                                                   player_ground_hit_contact,
                                                   player_ground_hit_heavy,
                                                   player_ground_hit_sequence,
                                                   player_ground_hit_blast,
                                                   player_ground_hit_trail,
                                                   player_ground_hit_knockdown,
                                                   player_ground_hit_trio};

PlayerMove player_resume_moves[CONTACT_COUNT] = {
    player_ground_leave,
    player_ground_leave,
    player_ground_leave,
    player_ground_leave,
    player_ground_leave,
    player_ground_leave,
    player_ground_leave,
    player_ground_leave,
    player_ground_skate,
    player_ground_slope,
    player_ground_bump_left,
    player_ground_bump_right,
    player_ground_stagger_reverse,
    player_ground_stagger_reverse_damage,
    player_ground_stagger_brake_reverse,
    player_ground_stagger_forward,
    player_ground_stagger_forward_damage,
    player_ground_stagger_brake_forward,
    player_ground_enter_wall_ride,
    player_ground_enter_grind};
