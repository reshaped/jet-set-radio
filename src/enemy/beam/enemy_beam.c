#include "collision/body_model.h"
#include "enemy/rates.h"
#include "enemy/beam/beam.h"
#include "player/player_contact_motion.h"

#pragma aligndata8(enemy_beam_animations)
TaskCallback enemy_beam_animations[] = {
    beam_motion_turn,
    beam_motion_fire,
    beam_motion_begin_retreat,
    beam_motion_retreat,
};

BoundingSphere enemy_beam_bounds = {{0, 10.342F, 0}, 10};

/* 30 degrees, in 1/65536 turns, as VEHICLE_AIM_STEP is */
#define SNIPER_TURN_STEP 5461

BeamSettings enemy_beam_settings = {
    400,    500, SNIPER_TURN_STEP, KMH(30),    KMH(2.16),   2,         KMH(40),
    KMH(2), 50,  FRAMES(150),      FRAMES(60), FRAMES(120), FRAMES(45)};

static Vec3 joint9[] = {{-2.1204F, -13.2194F, 1.2148F},
                        {-1.6458F, 11.1784F, 1.2148F}};
static Vec3 joint9_world[2];
static JointPoints beam_joints[] = {{9, 2, joint9, joint9_world},
                                    {-1, 0, 0, 0}};
JointPoints *enemy_beam_points = beam_joints;

CapsuleBounds enemy_beam_segment = {{0, 0, 0}, {0, 0, 0}, 1};
CollisionModel enemy_beam_model = {
    SHAPE_CAPSULE, 25,        &enemy_beam_segment, 0, {0, 0, 0},
    {0, 0, 0},     {1, 1, 1}, {0, 0, 0},           0, 0};

static CapsuleBounds body_segment = {
    {0, 17.6098F, 0.1778F}, {0, 2.7153F, 0.4149F}, 2.628F};
CollisionModel enemy_beam_body = {
    SHAPE_CAPSULE, BODY_ENEMY, &body_segment, 0, {0, 0, 0},
    {0, 0, 0},     {1, 1, 1},  {0, 0, 0},     0, 0};

TaskCallback enemy_beam_states[] = {
    beam_start,        beam_wait_for_activation,
    beam_check_path,   beam_track,
    beam_fire,         beam_wait_for_reset,
    beam_aim_retreat,  beam_turn_retreat,
    beam_move_retreat,
};

BeamStrip enemy_beam_vertices = {
    {{{0, 0.1F, 0}, BEAM_COLOR}, {{0, -0.1F, 0}, BEAM_COLOR}}};
