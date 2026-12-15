#include "enemy/squad/relay.h"
#include "enemy/rates.h"
#include "enemy/squad/enemy_squads.h"
#include "enemy/enemy_groups.h"
#include "draw/material.h"
#include "enemy/enemy_joint_points.h"

Vec3 member_hold_grab_points[3] = {{-3, 0, -8}, {3, 0, -8}, {0, 0, 8}};

#pragma aligndata8(close_offsets)
static SquadOffsets close_offsets = CLOSE_SQUAD_OFFSETS;
Vec3 *riot_police_formations[] = SQUAD_ROWS(close_offsets);
EnemyMovement riot_police_movement = {
    FRAMES(900), FRAMES(150), FRAMES(150), KMH(20), KMH(30), KMH(3),
    KMH(0.5),    KMH(0.33),   40,          20,      20,      10,
    3,           5,           100,         300,     600,     KMH(1),
    KMH(30),     80,          FRAMES(24),  0x1555,  0x038e,  0};
EnemyTiming riot_police_timing = {FRAMES(120), FRAMES(90), FRAMES(300), 200.0F,
                                  0};
TaskCallback riot_police_actions[] = {SQUAD_ACTIONS, 0};

static SquadOffsets wide_offsets = {
    {{0, 0, 0}, {0, 0, 15}},
    {{-10, 0, 0}, {10, 0, 0}, {0, 0, 15}},
    {{0, 0, 0}, {-15, 0, 18}, {15, 0, 18}, {0, 0, 33}},
    LARGE_SQUAD_OFFSETS};
Vec3 *riot_police_wide_formations[] = SQUAD_ROWS(wide_offsets);
EnemyMovement riot_police_wide_movement = {
    FRAMES(900), FRAMES(150), FRAMES(150), KMH(25), KMH(27), KMH(3),
    KMH(1),      KMH(1),      100,         20,      20,      100,
    3,           5,           100,         300,     600,     KMH(2.16),
    KMH(30),     100,         FRAMES(30),  0x1555,  0x038e,  0};
RelayTiming riot_police_wide_timing = {FRAMES(90), FRAMES(6)};

static Vec3 joint9_offsets[] = {
    {-0.2097F, -6.7511F, 0.9011F},
    {-0.2097F, -6.0F, 0.9011F},
};
static JointPoints joint_targets[] = {
    {9, 2, joint9_offsets, riot_police_joint9_positions},
    {-1, 0, 0, 0},
};
JointPoints *riot_police_joint_targets = joint_targets;

TaskCallback riot_police_wide_actions[] = {member_action_start,
                                           member_action_wait,
                                           member_action_wake,
                                           member_action_move,
                                           riot_police_member_begin_effect,
                                           riot_police_member_update_effect,
                                           0,
                                           0,
                                           SQUAD_ACTIONS_8_TO_18,
                                           0};

TaskCallback riot_police_motion_steps[] = {
    SQUAD_MOTION_STEPS, riot_police_member_motion_enter,
    riot_police_member_motion_active, riot_police_member_motion_recover, 0};

BoundingSphere riot_police_bounds = {{0, 0, 0}, 20.0F};

TaskCallback member_effect_states[] = {
    start_member_effect_targeting, member_effect_arc,    member_effect_start,
    member_effect_advance,         member_effect_finish,
};

NinjaMaterial member_effect_initial_color = {0, 0, 0, 0};
/* target_member_effect, offset_member_effect and lead_member_effect each copy
 * one of these. each sets only y, so x and z stay 0 */
Angles direct_aim_angles = {0, 0, 0};
Angles offset_aim_angles = {0, 0, 0};
Angles lead_aim_angles = {0, 0, 0};
