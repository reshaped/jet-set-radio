#include "enemy/enemy_movement.h"
#include "enemy/rates.h"
#include "player/player_contact_motion.h"

/* indexed by a dog's animation, a DogAnimation. idle, wait and wake take
 * MemberAnimation's numbers */
TaskCallback pack_motions[] = {
    pack_motion_idle,
    pack_motion_move,
    0,
    0,
    pack_motion_stride_step,
    pack_motion_takeoff,
    0,
    pack_motion_land,
    pack_motion_wait,
    pack_motion_wake,
    0,
    0,
    0,
    0,
    0,
    0,
    pack_motion_begin_action,
    pack_motion_select_action,
    pack_motion_action_land,
    pack_motion_action_end,
    pack_motion_airborne,
    0,
};

BoundingSphere pack_bounds = {{0, 6.21F, 0.4635F}, 9.0F};

#define PACK_CAPSULE {{0, 5.8312F, 5.3454F}, {0, 4.9276F, -4.2421F}, 2.8643F}

static CapsuleBounds pack_capsule = PACK_CAPSULE;
CollisionModel pack_capsule_model =
    BODY_MODEL(SHAPE_CAPSULE, BODY_ENEMY, &pack_capsule);
static CapsuleBounds pack_alt_capsule = PACK_CAPSULE;
CollisionModel pack_alt_capsule_model =
    BODY_MODEL(SHAPE_CAPSULE, BODY_GUARD_ALT, &pack_alt_capsule);

/* pack_formations[n - 1] is the row for a pack of n. it has a place for each
 * dog, then the point update_enemy_squad makes the pack's goal */
static Vec3 pack_formation_1[] = {
    {0, 0, 0},
    {0, 0, 7},
};
static Vec3 pack_formation_2[] = {
    {9, 0, 0},
    {-9, 0, 0},
    {0, 0, 7},
};
static Vec3 pack_formation_3[] = {
    {0, 0, 0},
    {9, 0, 3},
    {-9, 0, 3},
    {0, 0, 8},
};
static Vec3 pack_formation_4[] = {
    {-8, 0, 0}, {23, 0, 6}, {-23, 0, 12}, {8, 0, 18}, {0, 0, 33},
};
static Vec3 pack_formation_5[] = {
    {0, 0, 0}, {-25, 0, 7}, {25, 0, 7}, {-14, 0, 18}, {14, 0, 18}, {0, 0, 33},
};
Vec3 *pack_formations[] = {
    pack_formation_1, pack_formation_2, pack_formation_3,
    pack_formation_4, pack_formation_5,
};

/* a waiting dog paces between two points, 20 to either side of its place.
 * pack_member_start reads them from the row of the dog's index in the pack.
 * every row is the same */
Vec3 pack_pace_offsets[5][2] = {
    {{20, 0, 0}, {-20, 0, 0}}, {{20, 0, 0}, {-20, 0, 0}},
    {{20, 0, 0}, {-20, 0, 0}}, {{20, 0, 0}, {-20, 0, 0}},
    {{20, 0, 0}, {-20, 0, 0}},
};

EnemyMovement pack_movement = {
    FRAMES(900), FRAMES(105), FRAMES(150), KMH(25), KMH(27), KMH(3),
    KMH(0.33),   KMH(0.67),   40.0F,       20.0F,   20.0F,   10.0F,
    3.0F,        5.0F,        100.0F,      300.0F,  600.0F,  KMH(1.17),
    KMH(30),     80.0F,       FRAMES(21),  0x0aaa,  0x0300,  0};

/* setup_pack_formation points movement_interval, the last field, at
 * pack_movement.interval */
EnemyTiming pack_timing = {FRAMES(75), FRAMES(60), FRAMES(300), 200.0F, 0};

Vec3 pack_turn_offsets[] = {
    {2.05F, -5.96F, 2.83F},
    {-0.55F, -7.94F, 9.53F},
};
Vec3 pack_action_offsets[] = {
    {0.96F, -7.2F, -7.68F},
    {0.75F, -9.35F, -9.75F},
};
float pack_action_ranges[] = {10.57F, 13.5F};
int pack_turn_angle = 0x111b;

/* indexed by a dog's state: MemberAction's numbers up to MEMBER_CHECK_GRAB,
 * then DogAction's */
TaskCallback pack_actions[] = {
    pack_member_start,
    pack_member_wait,
    member_action_wake,
    member_action_move,
    squad_jump_start,
    pack_member_airborne,
    0,
    0,
    member_action_approach,
    member_action_decelerate,
    member_action_slide_forward_a,
    member_action_slide_forward_b,
    member_action_recover_forward,
    member_action_slide_reverse_a,
    member_action_slide_reverse_b,
    member_action_recover_reverse,
    hold_player_grab,
    pack_member_jump_a,
    pack_member_jump_b,
    pack_member_begin_jump,
    pack_member_launch,
    pack_member_resume,
    0,
};
