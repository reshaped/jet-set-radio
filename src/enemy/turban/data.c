#include "enemy/turban/turban.h"
#include "enemy/rates.h"

TaskCallback turban_motion_steps[TURBAN_ANIM_COUNT] = {
    turban_motion_idle,         turban_motion_run,
    turban_motion_slow,         turban_motion_stop,
    turban_motion_wake,         turban_motion_rest,
    turban_motion_rest_overlay, turban_motion_trail_start,
    turban_motion_trail_loop,   turban_motion_trail_end,
    turban_motion_jump,         turban_motion_land,
};

BoundingSphere turban_bounds = {{0.0F, 8.6827F, 0.0F}, 8.0F};

static CapsuleBounds capsule = {
    {0.0F, 15.2972F, 0.2371F},
    {0.0F, 2.4188F, 0.1778F},
    2.3625F,
};
CollisionModel turban_body_23 = {
    SHAPE_CAPSULE, 23, &capsule, 0, {0}, {0}, {1.0F, 1.0F, 1.0F}, {0}, 0, 0,
};
static BoundingSphere sphere = {{0}, 3.0F};
CollisionModel turban_body_27 = {
    SHAPE_SPHERE, 27, &sphere, 0, {0}, {0}, {1.0F, 1.0F, 1.0F}, {0}, 0, 0,
};

TurbanSettings turban_settings = {
    FRAMES(900), FRAMES(90), FRAMES(150), KMH(30),        KMH(35),      KMH(5),
    KMH(0.5),    KMH(2),     50.0F,       {20.0F, 20.0F}, 20.0F,        2.0F,
    2.0F,        100.0F,     300.0F,      600.0F,         KMH(2.16),    KMH(30),
    100.0F,      FRAMES(30), 5461,        1820,           FRAMES(9000),
};

static Vec3 joint_positions[2] = {
    {-0.0526F, -4.9536F, 5.5123F},
    {-0.0526F, -5.2459F, 6.4686F},
};
static JointPoints joints[2] = {
    {9, 2, joint_positions, 0},
    {-1, 0, 0, 0},
};
JointPoints *turban_joints = joints;

TaskCallback turban_states[TURBAN_STATE_COUNT] = {
    turban_start,
    turban_wait_for_path,
    turban_wait_for_wake,
    turban_plan_route,
    turban_follow_path,
    turban_approach_target,
    turban_return_to_region,
    turban_start_trail,
    turban_pursue_player,
    turban_end_trail,
    turban_rest,
    turban_wait_for_patrol,
    turban_patrol,
    turban_prepare_jump,
    turban_jump,
    turban_land,
};

Vec3 turban_origin = {0};
Vec3 turban_quad[4] = {
    {-0.15F, 0.15F, 0.0F},
    {0.15F, -0.15F, 0.0F},
    {0.15F, 0.15F, 0.0F},
    {-0.15F, -0.15F, 0.0F},
};
int turban_reserved[1] = {0};
