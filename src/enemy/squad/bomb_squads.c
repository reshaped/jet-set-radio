#include "enemy/squad/bomb_member.h"
#include "enemy/rates.h"
#include "enemy/squad/enemy_squads.h"
#include "enemy/enemy_joint_points.h"

TaskCallback bomb_motion_steps[] = {
    SQUAD_MOTION_STEPS, bomb_member_motion_extra, bomb_member_motion_loop};

static SquadOffsets close_offsets = CLOSE_SQUAD_OFFSETS;
Vec3 *bomb_formations[] = SQUAD_ROWS(close_offsets);
EnemyMovement bomb_movement = {
    FRAMES(900), FRAMES(105), FRAMES(150), KMH(25), KMH(34), KMH(3),
    KMH(1.67),   KMH(1),      40,          20,      20,      20,
    10,          15,          100,         300,     600,     KMH(1),
    KMH(30),     90,          FRAMES(27),  0x1555,  0x038e,  0};
EnemyTiming bomb_timing = {FRAMES(30), FRAMES(90), FRAMES(150), 200.0F, 0};
EnemyMovement bomb_fast_movement = {
    FRAMES(900), FRAMES(150), FRAMES(150), KMH(30), KMH(35), KMH(5),
    KMH(1.67),   KMH(2),      60,          20,      20,      20,
    10,          15,          100,         300,     600,     KMH(1),
    KMH(30),     80,          FRAMES(24),  0x1555,  0x071c,  FRAMES(9000)};
EnemyTiming bomb_fast_timing = {FRAMES(75), FRAMES(150), FRAMES(300), 200.0F,
                                0};

/* the two pulses ride joints 9 and 11, at the same offset from each */
static Vec3 joint9_offset = {0, -3.27F, 2.77F};
static Vec3 joint11_offset = {0, -3.27F, 2.77F};
static JointPoints joint_targets[] = {
    {9, 1, &joint9_offset, &bomb_joint9_position},
    {11, 1, &joint11_offset, &bomb_joint11_position},
    {-1, 0, 0, 0},
};
JointPoints *bomb_joint_targets = joint_targets;

TaskCallback bomb_actions[] = {
    member_action_start,  bomb_member_wait,           member_action_wake,
    bomb_member_approach, squad_jump_start,           bomb_member_airborne,
    member_action_fall,   member_action_release_grab, SQUAD_ACTIONS_8_TO_18,
    bomb_member_noop,     bomb_member_recover};
