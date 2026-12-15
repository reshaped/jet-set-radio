/* this source holds the fire squad's data and then the patrol car's, in the
 * image's order */
#include "enemy/fire_squad/fire_squad.h"
#include "enemy/rates.h"
#include "enemy/enemy_groups.h"
#include "draw/material.h"
#include "enemy/patrol_car/states.h"
#include "enemy/enemy_joint_points.h"

TaskCallback fire_squad_motion_steps[] = {
    SQUAD_MOTION_STEPS, fire_squad_member_motion_windup,
    fire_squad_trail_motion, fire_squad_member_motion_finish_trail,
    fire_squad_member_motion_loop};

BoundingSphere fire_squad_bounds = {{0, 9.2442F, -0.5054F}, 10};

static SquadOffsets formation = CLOSE_SQUAD_OFFSETS;
Vec3 *fire_squad_formations[] = SQUAD_ROWS(formation);

EnemyMovement fire_squad_movement = {
    FRAMES(900), FRAMES(105), FRAMES(150), KMH(25), KMH(27), KMH(3),
    KMH(1.67),   KMH(1),      35,          20,      20,      35,
    3,           5,           100,         300,     600,     KMH(2.16),
    KMH(30),     100,         FRAMES(30),  0x1555,  0x038e,  0};
RelayTiming fire_squad_timing = {FRAMES(15), 1};

EnemyMovement fire_squad_fast_movement = {
    FRAMES(900), FRAMES(150), FRAMES(150), KMH(30), KMH(35), KMH(5),
    KMH(1.67),   KMH(2),      70,          20,      20,      70,
    10,          15,          100,         300,     600,     KMH(2.16),
    KMH(30),     100,         FRAMES(30),  0x1555,  0x038e,  FRAMES(9000)};
RelayTiming fire_squad_fast_timing = {FRAMES(15), 1};

static Vec3 offsets_16[] = {{-1.6F, -9.7F, 1}, {-1.83F, -10.7F, 1}};
static JointPoints joint_16[] = {{9, 2, offsets_16, 0}, {-1, 0, 0, 0}};
JointPoints *fire_squad_joint_targets = joint_16;

FireSquadTarget fire_squad_targets[] = {{{196.9F, 10.5F, -33.5F}, FRAMES(60)},
                                        {{-176.3F, 21.4F, -91.9F}, FRAMES(105)},
                                        {{51.5F, 147.2F, -125.2F}, FRAMES(45)},
                                        {{-64.4F, 94.8F, -163.9F}, FRAMES(75)}};

TaskCallback fire_squad_actions[] = {member_action_start,
                                     fire_squad_member_wait,
                                     fire_squad_member_wake,
                                     fire_squad_member_approach,
                                     fire_squad_member_turn,
                                     fire_squad_member_track_target,
                                     0,
                                     0,
                                     0,
                                     COMMON_ACTIONS,
                                     fire_squad_member_resume,
                                     fire_squad_member_choose_target,
                                     fire_squad_member_end_turn,
                                     fire_squad_member_recover,
                                     fire_squad_member_stand};

Angles fire_squad_initial_angles = {0};
Angles fire_squad_target_angles = {0};
float fire_squad_rates[] = {0.3F, 0.05F};
float fire_squad_fast_rates[] = {0.5F, 0.075F};
BoundingSphere fire_squad_sphere = {{0, 0, 0}, 3};
CollisionModel fire_squad_sphere_model =
    BODY_MODEL(SHAPE_SPHERE, 29, &fire_squad_sphere);

TaskCallback fire_squad_states[] = {
    fire_squad_member_trail_start, fire_squad_member_trail_extend,
    fire_squad_member_trail_retract, fire_squad_member_trail_finish};
NinjaMaterial fire_squad_material = {0};
unsigned fire_squad_reserved = 0;

BoundingSphere patrol_car_bounds = {{-0.0F, 5.22946F, -14.75956F}, 30};
EnemyDrive patrol_car_drive = DRIVE_SETTINGS;
Vec3 patrol_car_rear_offsets[] = {{-7.7F, 0, -25}, {7.7F, 0, -25}};
TrailSettings patrol_car_trail = TRAIL_SETTINGS;

static Vec3 offsets_20[] = {{0, 17.48F, -2.72F}, {0, 14.35F, -2.72F}};
static JointPoints joint_20[] = {
    {1, 2, offsets_20, patrol_car_joint1_positions}, {-1, 0, 0, 0}};
JointPoints *patrol_car_joint_targets = joint_20;

PatrolCarState patrol_car_actions[] = {
    patrol_car_noop,        patrol_car_select_turn,  patrol_car_select_turn,
    patrol_car_select_turn, patrol_car_select_turn,  patrol_car_select_turn,
    patrol_car_select_turn, patrol_car_select_turn,  patrol_car_select_turn,
    patrol_car_steer_turn,  patrol_car_steer_turn,   patrol_car_leave_turn,
    patrol_car_phase_brake, patrol_car_enter_impact, patrol_car_enter_selected,
    patrol_car_stop,        patrol_car_turn_sound};

Angles patrol_car_initial_point = {0};
Angles patrol_car_initial_offset = {0};
Vec3 patrol_car_initial_direction = {0};
Vec3 patrol_car_initial_contact = {0};

PatrolCarState patrol_car_states[] = {
    patrol_car_start,         patrol_car_wait_for_activation,
    patrol_car_impact,        patrol_car_lift,
    patrol_car_brake,         patrol_car_detail_a,
    patrol_car_detail_b,      patrol_car_turned_a,
    patrol_car_turned_b,      patrol_car_finish_turn_a,
    patrol_car_finish_turn_b, patrol_car_blend_turn_a,
    patrol_car_blend_turn_b,  patrol_car_idle,
    patrol_car_begin_turn_a,  patrol_car_begin_turn_b,
    patrol_car_complete,      0};
