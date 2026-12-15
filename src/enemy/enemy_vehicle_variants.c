#include "enemy/enemy_groups.h"
#include "enemy/rates.h"
#include "enemy/enemy_vehicle.h"

#pragma aligndata8(parachutist_vehicle_state_callbacks)
TaskCallback parachutist_vehicle_state_callbacks[VEHICLE_ANIM_COUNT] = {
    parachutist_vehicle_motion_idle,
    parachutist_vehicle_motion_ready,
    parachutist_vehicle_motion_fire,
    parachutist_vehicle_motion_finish,
};

TaskCallback riot_police_vehicle_state_callbacks[VEHICLE_ANIM_COUNT] = {
    vehicle_motion_idle,
    riot_police_vehicle_motion_ready,
    riot_police_vehicle_motion_fire,
    riot_police_vehicle_motion_finish,
};

VehicleRanges killer_vehicle_ranges = {100, 300, 600, VEHICLE_AIM_STEP};
EnemyActionTiming killer_vehicle_timing = {
    FRAMES(120), 0, 100, 5, FRAMES(30), FRAMES(6), 5, FRAMES(105), FRAMES(45)};

static Vec3 killer_vehicle_joint_offsets[] = {{-1.0662F, -7.1673F, 0.921F},
                                              {-0.9681F, -6.8705F, 0.921F}};
static Vec3 killer_vehicle_joint_world[2];
static JointPoints killer_vehicle_joint_points[] = {
    {9, 2, killer_vehicle_joint_offsets, killer_vehicle_joint_world},
    {-1, 0, 0, 0}};
JointPoints *killer_vehicle_targets = killer_vehicle_joint_points;

TaskCallback killer_vehicle_actions[VEHICLE_ACTION_COUNT] = {
    vehicle_action_start,        vehicle_action_wait,
    vehicle_action_track_yaw,    vehicle_action_load_timing,
    vehicle_action_track_target, vehicle_clear_aim,
};

TaskCallback killer_vehicle_state_callbacks[VEHICLE_ANIM_COUNT] = {
    vehicle_motion_idle,
    killer_vehicle_motion_ready,
    killer_vehicle_motion_fire,
    killer_vehicle_motion_finish,
};

BoundingSphere parachutist_vehicle_bounds = {{0, 32.73F, 0}, 21};
VehicleRanges parachutist_vehicle_ranges = {200, 400, 700, VEHICLE_AIM_STEP};
EnemyActionTiming parachutist_vehicle_timing = {
    FRAMES(120), 0, 100, 5, FRAMES(30), FRAMES(3), 5, FRAMES(105), FRAMES(45)};

static Vec3 parachutist_vehicle_joint_offsets[] = {
    {-1.8623F, -11.5911F, 0.9183F}, {-1.5956F, -10.4435F, 0.9183F}};
static Vec3 parachutist_vehicle_joint_world[2];
static JointPoints parachutist_vehicle_joint_points[] = {
    {9, 2, parachutist_vehicle_joint_offsets, parachutist_vehicle_joint_world},
    {-1, 0, 0, 0}};
JointPoints *parachutist_vehicle_targets = parachutist_vehicle_joint_points;

TaskCallback parachutist_vehicle_actions[VEHICLE_ACTION_COUNT] = {
    vehicle_action_start,        vehicle_action_wait,
    vehicle_action_track_yaw,    vehicle_action_load_timing,
    vehicle_action_track_target, vehicle_clear_aim,
};

BoundingSphere riot_police_vehicle_bounds = {{0, 15.2F, 0}, 80};
Vec3 riot_police_vehicle_trail_offsets[] = {{0, 17.48F, -14.1274F},
                                            {0, 14.35F, -14.1274F}};
Vec3 riot_police_vehicle_front_trail_offsets[] = {{0, 34.96F, 44.55F},
                                                  {0, 32.33F, 44.55F}};
Vec3 riot_police_vehicle_rear_trail_offsets[] = {{0, 34.96F, -44.69F},
                                                 {0, 32.33F, -44.69F}};

VehicleRanges riot_police_vehicle_ranges = {100, 300, 600, VEHICLE_AIM_STEP};
EnemyActionTiming riot_police_vehicle_timing = {
    FRAMES(150), FRAMES(6), 100, 3, FRAMES(6), FRAMES(90), 5, 0, 0};

static Vec3 riot_police_vehicle_joint_offsets[] = {
    {-0.2097F, -6.7511F, 0.9011F}, {-0.2097F, -6.0F, 0.9011F}};
static Vec3 riot_police_vehicle_joint_world[2];
static JointPoints riot_police_vehicle_joint_points[] = {
    {9, 2, riot_police_vehicle_joint_offsets, riot_police_vehicle_joint_world},
    {-1, 0, 0, 0}};
JointPoints *riot_police_vehicle_targets = riot_police_vehicle_joint_points;

TaskCallback riot_police_vehicle_actions[VEHICLE_ACTION_COUNT] = {
    vehicle_action_start,    vehicle_action_wait,      vehicle_action_track_yaw,
    riot_police_vehicle_aim, riot_police_vehicle_fire, vehicle_clear_aim,
};
