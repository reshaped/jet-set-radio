#include "enemy/enemy_movement.h"
#include "enemy/rates.h"
#include "enemy/squad/enemy_squads.h"
#include "enemy/vehicle/driver.h"
#include "enemy/enemy_joint_points.h"
#include "player/player_contact_motion.h"

TaskCallback enemy_squad_states[] = {
    squad_state_start,   squad_state_wait,
    squad_state_delay,   squad_state_plan,
    squad_state_follow,  squad_state_approach,
    squad_state_return,  squad_state_attack,
    squad_state_recover, squad_state_pause,
    squad_state_stop,    squad_state_leave,
    squad_state_signal,  0,
};

TaskCallback driver_states[] = {
    driver_begin_route,
    driver_wait_for_path,
    driver_follow_route,
    driver_pause,
};

TaskCallback squad_attack_states[] = {
    squad_attack_prepare,        squad_attack_wait_for_turn,
    squad_attack_dispatch,       squad_attack_wait_for_members,
    squad_attack_wait_for_clear, 0,
};

TaskCallback squad_cycle_states[] = {
    squad_cycle_start,
    squad_cycle_wait,
    squad_cycle_trigger,
    squad_cycle_repeat,
};

TaskCallback squad_relay_states[] = {
    squad_relay_start,   squad_relay_wait,   squad_relay_delay,
    squad_relay_trigger, squad_relay_finish, 0,
};

TaskCallback squad_action_states[] = {
    squad_action_start,
    squad_action_wait,
    squad_action_trigger,
    squad_action_repeat,
};

/* two bodies of one size, which differ in the part a contact reports */
#define ENEMY_CAPSULE                                                          \
    {{0.0F, 15.2972F, 0.2371F}, {0.0F, 2.4188F, 0.1778F}, 2.3625F}

static CapsuleBounds enemy_capsule = ENEMY_CAPSULE;
CollisionModel enemy_capsule_model =
    BODY_MODEL(SHAPE_CAPSULE, BODY_ENEMY, &enemy_capsule);

static CapsuleBounds enemy_alt_capsule = ENEMY_CAPSULE;
CollisionModel enemy_alt_capsule_model =
    BODY_MODEL(SHAPE_CAPSULE, BODY_GUARD_ALT, &enemy_alt_capsule);

static Vec3 enemy_panel_vertices[] = {
    {-3.053679F, 0.0F, -1.175163F},
    {-3.053679F, 16.427446F, -1.175163F},
    {3.053679F, 0.0F, -1.175163F},
    {3.053679F, 16.427446F, -1.175163F},
};
static short enemy_panel_strip[] = {3, 2, 1, 0};
static Face enemy_panel_face = {
    {{0, 0, 0}, {0, 0, 0}}, enemy_panel_strip, 0x40000000U | 2, 1, 61};
static Geometry enemy_panel = {enemy_panel_vertices, &enemy_panel_face, 4, 1};
/* type 6 is COLLISION_MESH */
CollisionModel enemy_panel_model = {
    6,         1,         &enemy_panel, 0,
    {0, 0, 0}, {0, 0, 0}, {1, 1, 1},    {0.0F, 8.213723F, -1.175163F}};

static BoundingSphere enemy_sphere = {{0, 0, 0}, 3.0F};
CollisionModel enemy_sphere_model =
    BODY_MODEL(SHAPE_SPHERE, BODY_ENEMY, &enemy_sphere);

/* motion_points carries this point with joint 9 and writes it to
 * enemy_joint9_position */
static Vec3 joint9_offset = {0.0F, 4.1F, 2.8F};
static JointPoints enemy_joint_points[] = {
    {9, 1, &joint9_offset, &enemy_joint9_position},
    {-1, 0, 0, 0},
};
JointPoints *enemy_joint_targets = enemy_joint_points;

BoundingSphere enemy_bounds = {{0.0F, 8.6827F, 0.0F}, 8.0F};
Vec3 enemy_turn_offsets[] = {
    {-1.41F, -12.74F, 7.45F},
    {-0.26F, -9.09F, 5.03F},
};
Vec3 enemy_action_offsets[] = {
    {0.32F, -12.69F, -2.37F},
    {0.49F, -9.26F, -15.5F},
};
float enemy_action_ranges[] = {13.0F, 18.0F};
int enemy_turn_angles[] = {0x2239, 0};

/* police_formations[n - 1] is the row for a squad of n. each row has one point
 * more than its squad, on the center line at the greatest z */
static Vec3 enemy_formation_1[] = {
    {0, 0, -10},
    {0, 0, 15},
};
static Vec3 enemy_formation_2[] = {
    {-10, 0, -10},
    {10, 0, -10},
    {0, 0, 15},
};
static Vec3 enemy_formation_3[] = {
    {0, 0, -10},
    {15, 0, 8},
    {-15, 0, 8},
    {0, 0, 33},
};
static Vec3 enemy_formation_4[] = {
    {8, 0, -10}, {-23, 0, -4}, {23, 0, 2}, {-8, 0, 8}, {0, 0, 33},
};
static Vec3 enemy_formation_5[] = {
    {0, 0, -10}, {25, 0, -3}, {-25, 0, -3}, {14, 0, 8}, {-14, 0, 8}, {0, 0, 33},
};
Vec3 *police_formations[] = {
    enemy_formation_1, enemy_formation_2, enemy_formation_3,
    enemy_formation_4, enemy_formation_5,
};

EnemyMovement police_movement = {
    FRAMES(900), FRAMES(150), FRAMES(150), KMH(20), KMH(25), KMH(3),
    KMH(0.5),    KMH(0.33),   40.0F,       20.0F,   20.0F,   10.0F,
    3.0F,        5.0F,        100.0F,      300.0F,  600.0F,  KMH(1),
    KMH(30),     80.0F,       FRAMES(24),  0x1555,  0x038e,  0};

/* setup_police points movement_interval, the last field, at
 * police_movement.interval */
EnemyTiming police_timing = {FRAMES(120), FRAMES(90), FRAMES(300), 200.0F, 0};

/* a police member's state indexes police_actions, and its animation indexes
 * police_motion_steps */
TaskCallback police_actions[] = {SQUAD_ACTIONS, 0};

TaskCallback police_motion_steps[] = {SQUAD_MOTION_STEPS};
