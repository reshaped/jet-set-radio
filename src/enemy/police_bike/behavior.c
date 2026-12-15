#include "enemy/enemy_groups.h"
#include "enemy/police_bike/states.h"
#include "enemy/enemy_joint_points.h"

BoundingSphere police_bike_bounds = {{0, 4.7382F, 1.1F}, 12};
EnemyDrive police_bike_drive = DRIVE_SETTINGS;
Vec3 police_bike_rear_offset = {0, 0, 14};
TrailSettings police_bike_trail = TRAIL_SETTINGS;

static Vec3 joint_offsets[] = {{0, 5.64F, -0.61F}, {0, 4.04F, -0.61F}};
static JointPoints joint_points[] = {
    {1, 2, joint_offsets, police_bike_joint1_positions}, {-1, 0, 0, 0}};
JointPoints *police_bike_joint_targets = joint_points;

PoliceBikeState police_bike_actions[] = {
    police_bike_noop,           police_bike_select_turn,
    police_bike_select_turn,    police_bike_select_turn,
    police_bike_select_turn,    police_bike_select_turn,
    police_bike_select_turn,    police_bike_select_turn,
    police_bike_select_turn,    police_bike_steer_turn,
    police_bike_steer_turn,     police_bike_leave_turn,
    police_bike_enter_impact_a, police_bike_enter_impact_b,
    police_bike_start_pose,     police_bike_advance_recovery,
    police_bike_stop,           police_bike_turn_sound,
    police_bike_enter_selected};

Vec3 police_bike_initial_direction = {0};
Vec3 police_bike_initial_contact = {0};
PoliceBikeContactStates police_bike_contact_states = {
    {BIKE_IMPACT_A, BIKE_IMPACT_C, BIKE_IMPACT_D}};

PoliceBikeState police_bike_states[] = {
    police_bike_start,         police_bike_wait_for_activation,
    police_bike_impact_a,      police_bike_impact_b,
    police_bike_impact_c,      police_bike_impact_d,
    police_bike_turn_impact_a, police_bike_turn_impact_b,
    police_bike_blend_turn_a,  police_bike_blend_turn_b,
    police_bike_idle,          police_bike_begin_turn_a,
    police_bike_begin_turn_b,  police_bike_pose_hold,
    police_bike_pose_start,    police_bike_pose_loop,
    police_bike_pose_finish,   0};
