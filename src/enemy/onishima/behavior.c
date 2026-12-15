#include "enemy/onishima/onishima.h"
#include "enemy/rates.h"
#include "enemy/enemy_joint_points.h"

BoundingSphere onishima_bounds = {{0, 7.8965F, 0.9445F}, 7.62F};

static CapsuleBounds capsule = {
    {0, 13.1601F, 0.7705F}, {0, 2.4188F, 0.2371F}, 2.4385F};
CollisionModel onishima_capsule_model = BODY_MODEL(SHAPE_CAPSULE, 23, &capsule);

static BoundingSphere sphere = {{0, 0, 0}, 3};
CollisionModel onishima_sphere_model = BODY_MODEL(SHAPE_SPHERE, 23, &sphere);

EnemyMovement onishima_movement = {
    FRAMES(900), FRAMES(90), FRAMES(150), KMH(30), KMH(35), KMH(5),
    KMH(0.5),    KMH(2),     100,         20,      20,      20,
    2,           2,          100,         300,     600,     KMH(2.16),
    KMH(30),     100,        FRAMES(30),  0x1555,  0x071c,  FRAMES(9000)};
EnemyActionTiming onishima_timing = {
    FRAMES(54), 0, 250, 6, FRAMES(60), FRAMES(54), 1, FRAMES(54), FRAMES(45)};

static Vec3 effect_offsets[] = {{-0.1463F, -6.6444F, 1.4832F},
                                {-0.1463F, -6, 1.4832F}};
static JointPoints points[] = {
    {10, 2, effect_offsets, onishima_joint10_positions}, {-1, 0, 0, 0}};
JointPoints *onishima_joint_targets = points;

static Vec3 contact_offset = {-0.1463F, -4, 1.4832F};
static JointPoints point[] = {
    {10, 1, &contact_offset, &onishima_joint10_position}, {-1, 0, 0, 0}};
JointPoints *onishima_joint_target = point;

TaskCallback onishima_states[ONISHIMA_STATE_COUNT] = {
    onishima_start,
    onishima_wait_for_activation,
    onishima_plan_route,
    onishima_follow_route,
    onishima_approach_target,
    onishima_pursue_player,
    onishima_return_to_region,
    onishima_timed_approach,
    onishima_fire,
    onishima_finish_effect,
    onishima_rest,
    onishima_select_waypoint,
    onishima_turn_to_target,
    onishima_wait_for_patrol,
    onishima_patrol,
    onishima_interrupt_effect,
    onishima_resume,
    onishima_slide_forward_light,
    onishima_slide_forward_hard,
    onishima_recover_forward,
    onishima_slide_reverse_light,
    onishima_slide_reverse_hard,
    onishima_recover_reverse,
};

TaskCallback onishima_motion_steps[ONISHIMA_ANIM_COUNT] = {
    onishima_motion_idle,
    onishima_motion_run,
    onishima_motion_slow,
    onishima_motion_stop,
    onishima_motion_noop,
    onishima_motion_overlay_enter,
    onishima_motion_overlay_run,
    onishima_motion_overlay_exit,
    onishima_motion_enter_rest,
    onishima_motion_rest,
    onishima_motion_rest_overlay,
    onishima_motion_slide_forward_light,
    onishima_motion_slide_forward_hard,
    onishima_motion_recover_forward,
    onishima_motion_slide_reverse_light,
    onishima_motion_slide_reverse_hard,
    onishima_motion_recover_reverse,
    onishima_motion_hold,
};
