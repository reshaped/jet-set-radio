#include "enemy/enemy_vehicle.h"
#include "enemy/rates.h"

TaskCallback vehicle_group_states[VEHICLE_GROUP_STATE_COUNT + 1] = {
    vehicle_group_start,           vehicle_group_wait_for_members,
    vehicle_group_wait_for_target, vehicle_group_aim,
    vehicle_group_reset,           vehicle_group_stop,
    vehicle_group_wait_for_parts,  0,
};

BoundingSphere vehicle_bounds = {{0, 15.2F, 0}, 80.0F};
Vec3 vehicle_trail_offsets[] = {
    {0, 17.48F, -14.1274F},
    {0, 14.35F, -14.1274F},
};
Vec3 vehicle_front_trail_offsets[] = {
    {0, 34.96F, 44.55F},
    {0, 32.33F, 44.55F},
};
Vec3 vehicle_rear_trail_offsets[] = {
    {0, 34.96F, -44.69F},
    {0, 32.33F, -44.69F},
};

VehicleRanges vehicle_ranges = {100.0F, 300.0F, 600.0F, VEHICLE_AIM_STEP};
EnemyActionTiming vehicle_timing = {FRAMES(120), FRAMES(2),   100.0F,
                                    2,           FRAMES(6),   FRAMES(120),
                                    3,           FRAMES(105), FRAMES(54)};

static Vec3 vehicle_joint_world[2];

static Vec3 vehicle_joint_offsets[] = {
    {-0.1524F, -7.2159F, 0.83F},
    {-0.1524F, -6.0F, 0.83F},
};
static JointPoints vehicle_joint_points[] = {
    {9, 2, vehicle_joint_offsets, vehicle_joint_world},
    {-1, 0, 0, 0},
};
JointPoints *vehicle_joint_targets = vehicle_joint_points;

TaskCallback vehicle_actions[VEHICLE_ACTION_COUNT] = {
    vehicle_action_start,        vehicle_action_wait,
    vehicle_action_track_yaw,    vehicle_action_load_timing,
    vehicle_action_track_target, vehicle_clear_aim,
};
TaskCallback vehicle_state_callbacks[VEHICLE_ANIM_COUNT] = {
    vehicle_motion_idle,
    vehicle_motion_ready,
    vehicle_motion_fire,
    vehicle_motion_finish,
};
