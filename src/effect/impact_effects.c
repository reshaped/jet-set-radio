#include "enemy/enemy_impact.h"
#include "enemy/enemy_movement.h"
#include "draw/material.h"

#include "effect/trail_segments.h"

/* update_stage1_swing turns this axis by the prop's yaw. the sign of the
 * hit's other_direction's cross product with the result picks the way the
 * prop swings */
#pragma aligndata8(stage1_swing_axis)
Vec3 stage1_swing_axis = {1, 0, 0};

/* @bug motion_points reads the entry after each match. joint_9 and joint_11
 * hold one entry each, so the original walk reads the bytes past each array as
 * its next entry. the port ends each array with joint -1 */
#pragma aligndata8(offset_9)
static Vec3 offset_9 = {0, -3.27F, 2.77F};
Vec3 effect_point_9;
static JointPoints joint_9[] = {
    {9, 1, &offset_9, &effect_point_9},
#ifdef __GNUC__
    {-1, 0, 0, 0},
#endif
};
JointPoints *effect_joint_9 = joint_9;

static Vec3 offset_11 = {0, -3.27F, 2.77F};
Vec3 effect_point_11;
static JointPoints joint_11[] = {
    {11, 1, &offset_11, &effect_point_11},
#ifdef __GNUC__
    {-1, 0, 0, 0},
#endif
};
JointPoints *effect_joint_11 = joint_11;

/* the script trail's data, for script command SCRIPT_TRAIL. draw_script_trail
 * rewrites script_trail_sphere's radius for each segment it draws. nothing
 * reads script_trail_body_model */
BoundingSphere script_trail_sphere = {{0, 0, 0}, 3};
CollisionModel script_trail_body_model =
    BODY_MODEL(SHAPE_SPHERE, 29, &script_trail_sphere);

typedef struct ScriptTrail ScriptTrail;
void script_trail_start(ScriptTrail *);
void script_trail_extend(ScriptTrail *);
void script_trail_retract(ScriptTrail *);
void script_trail_finish(ScriptTrail *);

void (*script_trail_states[])(ScriptTrail *) = {
    script_trail_start, script_trail_extend, script_trail_retract,
    script_trail_finish};

TrailSource script_trail_path = {0, 0, 10000};
NinjaMaterial script_trail_material = {0};

/* the enemy impact's body, draw bounds and probes. probe k is a 20-unit segment
 * straight down to impact_segment_offsets[k] from the impact. as
 * register_enemy_impact's @bug says, the original takes k from 1 to 9.
 * impact_segment_offsets[9] lies one past the array, in the zeros that begin
 * impact_draw_material */
static BoundingSphere impact_sphere = {{0, 0, 0}, 20};
static CollisionModel impact_child_model =
    BODY_MODEL(SHAPE_SPHERE, 28, &impact_sphere);
CollisionModel impact_body_model = {
    SHAPE_NONE,          28, 0, 0, {0, 0, 0}, {0, 0, 0}, {1, 1, 1}, {0, 0, 0},
    &impact_child_model, 0};
BoundingSphere impact_draw_bounds = {{0, 2.83F, 0}, 31.8F};
Vec3 impact_segment_offsets[] = {{0, 0, 0},  {0, 0, 5},   {5, 0, 0},
                                 {0, 0, -5}, {-5, 0, 0},  {8, 0, 8},
                                 {8, 0, -8}, {-8, 0, -8}, {-8, 0, 8}};
NinjaMaterial impact_draw_material = {0};
NinjaMaterial impact_command_material = {0};
