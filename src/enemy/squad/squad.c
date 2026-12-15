#include "enemy/squad/squad_member.h"
#include "enemy/rates.h"

#pragma aligndata8(squad_animations)
SquadState squad_animations[] = {
    squad_motion_ready,
    squad_motion_idle,
    squad_motion_idle_overlay,
    squad_motion_turn_exit,
    squad_motion_turn_enter,
    squad_motion_raise,
    squad_motion_lower,
    squad_motion_reset,
    squad_motion_stop,
    squad_motion_aim,
    squad_motion_turn_a,
    squad_motion_turn_b,
    squad_motion_turn_hold,
    0,
    squad_motion_base_overlay_start,
    squad_motion_base_overlay_loop,
    squad_motion_base_overlay_finish,
    squad_motion_layer_overlay_start,
    squad_motion_layer_overlay_loop,
    squad_motion_layer_overlay_finish,
};

BoundingSphere squad_member_bounds = {{0, 8.6827F, -0.4148F}, 9};

/* a rocket squad of n members takes squad_formations[n - 1]. point i of the
 * row sets member i's goal, in the squad's frame turned half a turn. the row
 * ends in one more point, as a SquadOffsets row does, which
 * update_squad_group doesn't read */
static Vec3 formation_1[] = {{0, 0, 0}, {0, 0, 7}};
static Vec3 formation_2[] = {{9, 0, 0}, {-9, 0, 0}, {0, 0, 7}};
static Vec3 formation_3[] = {{0, 0, 0}, {9, 0, 3}, {-9, 0, 3}, {0, 0, 8}};
static Vec3 formation_4[] = {
    {-8, 0, 0}, {23, 0, 6}, {-23, 0, 12}, {8, 0, 18}, {0, 0, 33}};
static Vec3 formation_5[] = {{0, 0, 0},    {-25, 0, 7}, {25, 0, 7},
                             {-14, 0, 18}, {14, 0, 18}, {0, 0, 33}};
Vec3 *squad_formations[] = {formation_1, formation_2, formation_3, formation_4,
                            formation_5};

/* setup_rocket_squad gives ENEMY_ROCKET_ALT squad_alt_movement and
 * squad_alt_action, and other rocket squads squad_movement and
 * squad_action. it sets each action's range to its movement's. the actions'
 * own ranges, 250 and 150, are never read. turn_step, 3094, is 17 degrees a
 * tick */
#define MOVEMENT                                                               \
    {KMH(1.67), KMH(8.33),  150,        300,        700,         20,           \
     3094,      FRAMES(60), FRAMES(30), FRAMES(90), KMH(10),     KMH(10),      \
     KMH(70),   250,        KMH(5),     1.5F,       FRAMES(9000)}
SquadMovement squad_movement = MOVEMENT;
EnemyActionTiming squad_action = {
    FRAMES(30), 0, 250, 5, FRAMES(30), FRAMES(6), 5, FRAMES(60), FRAMES(45)};
SquadMovement squad_alt_movement = MOVEMENT;
EnemyActionTiming squad_alt_action = {
    FRAMES(30), 0, 150, 10, FRAMES(30), 0, 1, FRAMES(60), FRAMES(30)};

static Vec3 joint9[] = {{-1.253F, -8.7755F, 0.9236F},
                        {-1.0121F, -7.6801F, 0.9236F}};
static Vec3 joint6[] = {{0, -1.0528F, -2.3415F}, {0, 11.0858F, -0.5046F}};
static Vec3 joint6_world[2], joint9_world[2];
static JointPoints squad_joints[] = {
    {6, 2, joint6, joint6_world}, {9, 2, joint9, joint9_world}, {-1, 0, 0, 0}};
JointPoints *squad_joint_points = squad_joints;

SquadState squad_states[] = {
    squad_member_start,          squad_member_wait_for_activation,
    squad_member_poll_flags,     squad_member_aim,
    squad_member_turn,           squad_member_reset,
    squad_member_wait_for_reset, squad_member_stop,
    squad_member_enter_turn,     squad_member_wait_for_turn,
    squad_member_exit_turn,      squad_member_wait_for_idle,
    squad_member_lower,          squad_member_wait_for_lower,
    squad_member_raise,          squad_member_wait_for_raise,
};

SquadState squad_substates[] = {
    squad_member_select_overlay,     squad_member_wait_for_clear,
    squad_member_start_base_action,  squad_member_run_base_action,
    squad_member_finish_base_action, squad_member_start_layer_action,
    squad_member_run_layer_action,   squad_member_finish_layer_action,
};
