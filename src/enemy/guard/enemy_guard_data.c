#include "enemy/karate/karate.h"
#include "enemy/rates.h"

TaskCallback enemy_guard_states[GUARD_STATE_COUNT] = {
    enemy_guard_start,   enemy_guard_wait,     enemy_guard_plan,
    enemy_guard_follow,  enemy_guard_approach, enemy_guard_attack,
    enemy_guard_recover, enemy_guard_pause,    enemy_guard_stop,
    enemy_guard_leave,
};

TaskCallback guard_motions[] = {
    member_motion_idle,
    guard_motion_walk,
    member_motion_slow,
    member_motion_stop,
    guard_motion_choose_attack,
    0,
    0,
    0,
    member_motion_wait,
    member_motion_wake,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    guard_motion_raised_attack,
    guard_motion_low_attack,
};

BoundingSphere guard_bounds = {{0.0F, 14.3245F, 1.2445F}, 14.42F};

#define GUARD_CAPSULE {{0, 23.8153F, 0.8321F}, {0, 4.5315F, 0.9078F}, 4.4665F}

static CapsuleBounds guard_capsule = GUARD_CAPSULE;
CollisionModel guard_capsule_model =
    BODY_MODEL(SHAPE_CAPSULE, 23, &guard_capsule);
static CapsuleBounds guard_alt_capsule = GUARD_CAPSULE;
CollisionModel guard_alt_capsule_model =
    BODY_MODEL(SHAPE_CAPSULE, 22, &guard_alt_capsule);

static Vec3 guard_formation[] = {{0, 0, 0}, {0, 0, 7}};
Vec3 *guard_formations[] = {guard_formation};

EnemyMovement guard_movement = {
    FRAMES(300), FRAMES(150), FRAMES(150), KMH(10), KMH(15), KMH(3),
    KMH(0.33),   KMH(0.33),   30.0F,       20.0F,   20.0F,   20.0F,
    3.0F,        5.0F,        200.0F,      400.0F,  700.0F,  KMH(2.16),
    KMH(30),     60.0F,       FRAMES(21),  0x0e38,  0x02d8,  0};

static BoundingSphere guard_sphere = {{0, 0, 0}, 8.6F};
CollisionModel guard_sphere_model = BODY_MODEL(SHAPE_SPHERE, 27, &guard_sphere);

static Vec3 guard_joint_world[3];

static Vec3 guard_offset5 = {0, -13.5F, 0};
static Vec3 guard_offset10 = {0, -8.91F, 0};
static Vec3 guard_offset13 = {0, -8.91F, 0};

static JointPoints guard_joint_points[] = {
    {5, 1, &guard_offset5, &guard_joint_world[2]},
    {10, 1, &guard_offset10, &guard_joint_world[1]},
    {13, 1, &guard_offset13, &guard_joint_world[0]},
    {-1, 0, 0, 0},
};
JointPoints *guard_joint_targets = guard_joint_points;

TaskCallback guard_actions[] = {
    member_action_start,
    member_action_wait,
    member_action_wake,
    guard_member_approach,
    guard_member_turn,
    guard_member_wait_for_attack,
    0,
    0,
    0,
    member_action_decelerate,
};
