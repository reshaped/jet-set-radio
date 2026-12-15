#include "enemy/helicopter/effect.h"
#include "enemy/rates.h"
#include "draw/material.h"

#pragma aligndata8(helicopter_motion_steps)
TaskCallback helicopter_motion_steps[] = {
    helicopter_motion_move,      helicopter_motion_start_descent,
    helicopter_motion_descend,   helicopter_motion_finish_descent,
    helicopter_motion_fade_part, helicopter_motion_fade_parts,
    helicopter_motion_hold,      0,
};

BoundingSphere helicopter_bounds = {{0, 11.5266F, -16.28F}, 97};
BoundingSphere helicopter_alternate_bounds = {{-20, 20, -5}, 97};

static Vec3 joint0_world[2];
static Vec3 joint1_world[2];
static Vec3 joint1_offsets[] = {{0, -2.7037F, 15.4112F}, {0, -0.88F, 5.1F}};
static JointPoints joint1[] = {{1, 2, joint1_offsets, joint1_world},
                               {-1, 0, 0, 0}};
JointPoints *helicopter_joint1_targets = joint1;

static Vec3 upper[] = {{-19.5012F, -6.7861F, 13.5122F},
                       {19.5012F, -6.7861F, 13.5122F}};
static JointPoints upper_joints[] = {{0, 2, upper, joint0_world},
                                     {-1, 0, 0, 0}};
static Vec3 upper_wide[] = {{-23.6922F, -6.7861F, 13.5122F},
                            {23.6922F, -6.7861F, 13.5122F}};
static JointPoints upper_wide_joints[] = {{0, 2, upper_wide, joint0_world},
                                          {-1, 0, 0, 0}};
static Vec3 lower[] = {{-19.5012F, -10.977F, 13.5122F},
                       {19.5012F, -10.977F, 13.5122F}};
static JointPoints lower_joints[] = {{0, 2, lower, joint0_world},
                                     {-1, 0, 0, 0}};
static Vec3 lower_wide[] = {{-23.6922F, -10.977F, 13.5122F},
                            {23.6922F, -10.977F, 13.5122F}};
static JointPoints lower_wide_joints[] = {{0, 2, lower_wide, joint0_world},
                                          {-1, 0, 0, 0}};
JointPoints *helicopter_joint0_targets[] = {upper_joints, upper_wide_joints,
                                            lower_joints, lower_wide_joints};

static BoundingSphere body = {{0, 30, -20}, 30};
CollisionModel helicopter_body_model = BODY_MODEL(SHAPE_SPHERE, 30, &body);

Vec3 helicopter_pulse_points[] = {{-14.0721693F, -0.040802F, -31.4704819F},
                                  {-11.9427004F, 16.582592F, -10.3680534F},
                                  {19.2556496F, -0.096958F, -21.0400467F},
                                  {8.04229641F, 31.8697777F, -5.39568186F},
                                  {1.62773597F, 13.7077942F, -28.8215866F},
                                  {-20.7220669F, 23.0802193F, -20.3705673F},
                                  {25.2264404F, 0.020443F, -4.87079906F},
                                  {-31.0107975F, 0.284142F, -17.3301258F},
                                  {24.2046833F, 24.4520721F, -3.39294696F},
                                  {6.12284422F, 20.7854824F, -17.4815807F},
                                  {-37.4990578F, 0.099489F, -3.51194096F},
                                  {16.8937607F, -0.449683F, 15.8664837F},
                                  {-3.77444601F, -0.24148F, 8.57986259F},
                                  {12.9658794F, 11.3391151F, -1.12465501F}};

static BoundingSphere right = {{13.260749F, 9.995604F, -11.111286F}, 32};
CollisionModel helicopter_right_model = BODY_MODEL(SHAPE_SPHERE, 29, &right);
static BoundingSphere left = {{-24.462656F, 0.164105F, -19.853943F}, 32};
CollisionModel helicopter_left_model = BODY_MODEL(SHAPE_SPHERE, 29, &left);

HelicopterMovement helicopter_movement = {
    KMH(0.83), KMH(4.17), KMH(30),     600,        800, 20,
    300,       100,       300,         0xaaa,      64,  0xb6,
    0x5555,    3,         FRAMES(300), FRAMES(60), 0};
HelicopterMovement alternate_helicopter_movement = {
    KMH(0.83), KMH(4.17), KMH(30),     600,         800, 20,
    300,       100,       300,         0xaaa,       64,  0xb6,
    0x5555,    1,         FRAMES(150), FRAMES(150), 0};
EnemyActionTiming helicopter_timing = {
    FRAMES(120), 0, 100, 5, FRAMES(30), FRAMES(3), 5, FRAMES(105), FRAMES(45)};
EnemyActionTiming alternate_helicopter_timing = {
    FRAMES(120), 0, 100, 5, FRAMES(30), FRAMES(3), 5, FRAMES(105), FRAMES(45)};

HelicopterAction helicopter_actions[] = {
    helicopter_start,
    helicopter_wait_for_path,
    helicopter_select_stop,
    helicopter_follow_route,
    helicopter_brake,
    helicopter_turn,
    helicopter_approach_player,
    helicopter_track_player,
    helicopter_start_descent,
    helicopter_descend,
    helicopter_resume_route,
    helicopter_advance_route,
    helicopter_brake_for_turn,
    helicopter_face_player,
    helicopter_approach_stop,
    helicopter_prepare_landing,
    helicopter_land,
    helicopter_start_pulses,
    helicopter_emit_pulses,
};

HelicopterAction helicopter_detail_actions[] = {
    helicopter_start_detail,
    helicopter_fire,
    helicopter_wait_to_fire,
};

NinjaMaterial helicopter_material = {0};
static BoundingSphere detail = {{0, 0, 0}, 3};
CollisionModel helicopter_detail_collision =
    BODY_MODEL(SHAPE_SPHERE, 30, &detail);
Vec3 helicopter_trail_offset = {0, 0, -29};

TaskCallback helicopter_effect_steps[] = {
    start_helicopter_effect,
    helicopter_effect_flight,
    helicopter_effect_impact,
    helicopter_effect_expire,
};

NinjaMaterial helicopter_effect_material = {0};
Vec3 helicopter_x_axis = {1, 0, 0};
Vec3 helicopter_effect_corners[] = {
    {1.5F, 1.5F, 0}, {-1.5F, -1.5F, 0}, {1.5F, -1.5F, 0}, {-1.5F, 1.5F, 0},
    {4.5F, 4.5F, 0}, {-4.5F, -4.5F, 0}, {4.5F, -4.5F, 0}, {-4.5F, 4.5F, 0}};
