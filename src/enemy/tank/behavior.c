#pragma aligndata8(tank_part_bounds)
#pragma aligndata8(tank_states)

#include "enemy/tank/effect.h"
#include "enemy/rates.h"
#include "enemy/tank/group.h"
#include "enemy/enemy_groups.h"
#include "draw/material.h"

BoundingSphere tank_part_bounds = {{0, 11.8658F, 1.3467F}, 6};

static Vec3 joint4_offsets[] = {{-1.8623F, -11.5911F, 0.9183F},
                                {-1.5956F, -10.4435F, 0.9183F}};
static Vec3 joint4_world[2];
static JointPoints part_joints[] = {{4, 2, joint4_offsets, joint4_world},
                                    {-1, 0, 0, 0}};
JointPoints *tank_part_targets = part_joints;
EnemyActionTiming tank_part_timing = {
    FRAMES(120), 0, 100, 5, FRAMES(30), FRAMES(3), 5, FRAMES(105), FRAMES(45)};

TaskCallback tank_part_actions[] = {
    tank_part_start, tank_part_open,  tank_part_aim,
    tank_part_fire,  tank_part_close, 0,
};

TankAction tank_motion_steps[] = {
    tank_motion_idle,
    tank_motion_start,
    tank_motion_moving,
    tank_motion_brake,
    tank_motion_turn_start,
    tank_motion_turn_loop,
    tank_motion_turn_end,
    tank_motion_fire,
    0,
    tank_motion_overlay_enter,
    tank_motion_overlay_loop,
    tank_motion_overlay_exit,
};

BoundingSphere tank_bounds = {{0, 13.6167F, 0.831F}, 39};
static SquadOffsets formation = CLOSE_SQUAD_OFFSETS;
Vec3 *tank_formations[] = SQUAD_ROWS(formation);

TankMovement tank_movement = {
    KMH_PER_SEC(10), KMH_PER_SEC(20), KMH(5), KMH(5), KMH(30), 600, 800, 30,
    /* max_steering_step is 15 degrees a tick */
    0xaaa, 64, 1.3333334F, 16,
    /* max_turn_speed and aim_step are 3 degrees a tick */
    0x222, 0x222, 160, 150, 400};
EnemyActionTiming tank_timing = {FRAMES(90), FRAMES(9), 400, 1, 0, 0, 5, 0, 0};

VehicleRanges tank_ranges = {600, 800, 1820, 0};

/* target_tank points dst at the tank's barrel_points before each use */
static Vec3 joint2_offsets[] = {{0, 0, 31.2329F}, {0, 0, 20}};
static JointPoints joint2[] = {{2, 2, joint2_offsets, 0}, {-1, 0, 0, 0}};
JointPoints *tank_barrel_targets = joint2;

static Vec3 joint1_offset = {-1.2385F, 0, 0};
static Vec3 joint1_world;
static JointPoints joint1[] = {{1, 1, &joint1_offset, &joint1_world},
                               {-1, 0, 0, 0}};
JointPoints *tank_part_mount = joint1;

Vec3 tank_corners[] = {{-15.8F, 0, 18.5F},
                       {15.8F, 0, 18.5F},
                       {-15.8F, 0, -20.3F},
                       {15.8F, 0, -20.3F}};

TankAction tank_actions[] = {
    tank_start,        tank_wait_for_motion,         tank_move,
    tank_track_target, tank_wait_for_shot_animation, tank_brake,
    tank_turn,         tank_return_to_heading,
};

TankAction tank_stationary_actions[] = {
    tank_reset, 0, tank_resume, tank_track_target, tank_wait_for_shot_animation,
};

NinjaMaterial tank_material = {0};
NinjaMaterial tank_stationary_material = {0};
NinjaMaterial tank_detail_material = {0};

TankGroupAction tank_states[] = {
    tank_group_start,           tank_group_wait_for_path,
    tank_group_select_route,    tank_group_follow_route,
    tank_group_wait_for_range,  tank_group_turn,
    tank_group_approach_player, tank_group_advance_route,
};

static BoundingSphere sphere = {{0, 0, 0}, 3};
CollisionModel tank_sphere_model = BODY_MODEL(SHAPE_SPHERE, 25, &sphere);

TaskCallback tank_effect_steps[] = {
    start_tank_effect,
    update_tank_effect_flight,
    finish_tank_effect,
};
