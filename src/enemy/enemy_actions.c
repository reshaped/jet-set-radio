/* the tables of scene_trio, which the three rival crews share. each crew has
 * its own offsets on joint 15 */
#include "collision/bodies.h"
#include "enemy/rates.h"
#include "collision/model.h"
#include "task/task.h"
#include "enemy/enemy_joint_points.h"
#include "enemy/rivals/scene_trio.h"
#include "player/player_contact_motion.h"

BoundingSphere scene_enemy_action_bounds = {{0, 10.342F, 0}, 10};
TrioSettings scene_enemy_action_settings = {
    250, 400, 5461, {{KMH(30), 0.2F, 10}, {KMH(45), KMH(2), 15}}};

/* joint 15 carries one crew's pair, which init_scene_trio selects. the spray
 * leaves the second point, away from the first */
Vec3 love_shockers_spray_offsets[2] = {{0.83F, -2.84F, 0.14F},
                                       {1.55F, -3.41F, -0.26F}};
Vec3 poison_jam_spray_offsets[2] = {{1.72F, -2.18F, 2.55F},
                                    {2.58F, -2.68F, 2.47F}};
Vec3 noise_tanks_spray_offsets[2] = {{0.58F, -3.95F, 2.01F},
                                     {1.29F, -4.59F, 1.71F}};

static Vec3 joint_origin = {0, 0, 0};
JointPoints scene_enemy_action_points[] = {
    {11, 1, &joint_origin, &trio_joint_positions[0]},
    {15, 2, love_shockers_spray_offsets, &trio_joint_positions[1]},
    {-1}};

JointPoints *scene_enemy_action_targets = scene_enemy_action_points;

#define BODY_CAPSULE {{0, 15.2972F, 0.2371F}, {0, 2.4188F, 0.1778F}, 2.3625F}
#define ACTION_BODY(index)                                                     \
    {SHAPE_CAPSULE,                                                            \
     BODY_TRIO,                                                                \
     &capsules[index],                                                         \
     0,                                                                        \
     {0},                                                                      \
     {0},                                                                      \
     {1, 1, 1},                                                                \
     {0},                                                                      \
     0,                                                                        \
     0}

static CapsuleBounds capsules[3] = {BODY_CAPSULE, BODY_CAPSULE, BODY_CAPSULE};

CollisionModel scene_enemy_action_bodies[3] = {ACTION_BODY(0), ACTION_BODY(1),
                                               ACTION_BODY(2)};

/* indexed by the TRIO_ states */
TaskCallback scene_enemy_actions[6] = {
    scene_trio_start,          scene_trio_poll_flags,
    scene_trio_try_turn,       scene_trio_turn_and_move,
    scene_trio_move_or_delete, scene_trio_wait_for_motion};

Angles scene_enemy_action_origin = {0, 0, 0};
