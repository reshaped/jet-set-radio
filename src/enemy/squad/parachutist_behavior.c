#include "enemy/squad/parachutist_member.h"
#include "enemy/rates.h"
#include "enemy/enemy_groups.h"
#include "enemy/enemy_joint_points.h"

static SquadOffsets formation = {
    {{0, 0, 0}, {0, 0, 15}},
    {{-10, 0, 0}, {10, 0, 0}, {0, 0, 15}},
    {{0, 0, 0}, {-15, 0, 18}, {15, 0, 18}, {0, 0, 33}},
    LARGE_SQUAD_OFFSETS};
Vec3 *parachutist_formations[] = SQUAD_ROWS(formation);

static Vec3 offsets_1[] = {{0, 80, 96}};
static Vec3 offsets_2[] = {{-35, 80, 96}, {35, 91, 103}};
static Vec3 offsets_3[] = {{-5, 80, 96}, {-36, 105, 130}, {37.5F, 92, 122}};
static Vec3 offsets_4[] = {{-14.7F, 80, 96},
                           {46, 94.5F, 111},
                           {-47.5F, 99.5F, 121},
                           {13, 115.5F, 137}};
static Vec3 offsets_5[] = {{0, 80, 96},
                           {-46, 109, 133},
                           {46, 97, 125},
                           {-27.8F, 94.5F, 112},
                           {27.8F, 112.5F, 124}};
Vec3 *parachutist_offsets[] = {offsets_1, offsets_2, offsets_3, offsets_4,
                               offsets_5};

EnemyMovement parachutist_movement = {
    FRAMES(900), FRAMES(150), FRAMES(150), KMH(25), KMH(27), KMH(3),
    KMH(1),      KMH(1),      100,         20,      20,      100,
    3,           5,           100,         400,     700,     KMH(2.16),
    KMH(30),     100,         FRAMES(30),  0x1555,  0x038e,  0};
EnemyActionTiming parachutist_timing = {
    FRAMES(120), 0, 100, 5, FRAMES(30), FRAMES(6), 5, FRAMES(105), FRAMES(45)};

static Vec3 joint_offsets[] = {{-1.8623F, -11.5911F, 0.9183F},
                               {-1.5956F, -10.4435F, 0.9183F}};
static JointPoints joint_points[] = {
    {9, 2, joint_offsets, parachutist_joint9_positions}, {-1, 0, 0, 0}};
JointPoints *parachutist_joint_targets = joint_points;

TaskCallback parachutist_actions[] = {parachutist_member_start,
                                      parachutist_member_spawn_part,
                                      0,
                                      member_action_move,
                                      parachutist_member_begin_action,
                                      parachutist_member_track_target,
                                      0,
                                      0,
                                      0,
                                      COMMON_ACTIONS,
                                      parachutist_member_approach,
                                      parachutist_member_decelerate,
                                      parachutist_member_finish_action,
                                      0};

TaskCallback parachutist_motion_steps[] = {member_motion_idle,
                                           member_motion_stride,
                                           member_motion_slow,
                                           member_motion_stop,
                                           0,
                                           0,
                                           0,
                                           0,
                                           parachutist_member_motion_start,
                                           parachutist_member_motion_start,
                                           COMMON_MOTIONS,
                                           parachutist_member_motion_start,
                                           parachutist_member_motion_approach,
                                           parachutist_member_motion_action,
                                           parachutist_member_motion_effect,
                                           parachutist_member_motion_recover,
                                           0};

BoundingSphere parachutist_part_bounds[] = {{{0, 32.73F, 0}, 21},
                                            {{0, 13.1246F, -8.1538F}, 29.7F}};

TaskCallback parachutist_part_states[] = {
    parachutist_member_part_start, parachutist_member_part_attach,
    parachutist_member_part_advance, parachutist_member_part_hold};
