#include "enemy/denki/denki.h"
#include "enemy/rates.h"
#include "enemy/enemy_movement.h"
#include "player/player_contact_motion.h"

BoundingSphere denki_bounds = {{0.0F, 10.342F, 0.0F}, 10.0F};
DenkiTiming denki_timing = {400.0F, 500.0F, 3, FRAMES(60), FRAMES(120)};

static Vec3 joint_9 = {-0.1384F, -7.4792F, -0.1086F};
static Vec3 joint_11 = {0.1384F, -7.4792F, -0.1086F};
static Vec3 joint_1 = {0};

static JointPoints joints[] = {
    {1, 1, &joint_1, 0},
    {9, 1, &joint_9, 0},
    {11, 1, &joint_11, 0},
    {-1, 0, 0, 0},
};
JointPoints *denki_joints = joints;

static BoundingSphere sphere = {{0.0F, 10.342F, 0.0F}, 10.0F};
CollisionModel denki_sphere_model =
    BODY_MODEL(SHAPE_SPHERE, BODY_HEAVY, &sphere);

static CapsuleBounds capsule = {
    {0.0F, 17.6098F, 0.1778F},
    {0.0F, 2.7153F, 0.4149F},
    2.628F,
};
CollisionModel denki_capsule_model =
    BODY_MODEL(SHAPE_CAPSULE, BODY_ENEMY, &capsule);

DenkiState denki_states[DENKI_STATE_COUNT] = {
    denki_start,           denki_wait_for_activation, denki_charge,
    denki_wait_for_windup, denki_release_waves,       denki_cooldown,
};

DenkiState denki_motion_steps[DENKI_ANIM_COUNT + 1] = {
    denki_motion_start,   denki_motion_idle,  denki_motion_windup,
    denki_motion_release, denki_motion_reset, 0,
};

static CapsuleBounds wave_capsule = {
    {0.0F, 0.0F, -20.9433F},
    {0.0F, 0.0F, 20.9433F},
    10.0F,
};
CollisionModel denki_wave_model = BODY_MODEL(SHAPE_CAPSULE, 25, &wave_capsule);

TaskCallback denki_wave_states[DENKI_WAVE_STATE_COUNT] = {
    denki_wave_start,
    denki_wave_follow_ground,
    denki_wave_finish,
    denki_wave_remove,
};
