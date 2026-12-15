#include "motion/motion.h"
#include "collision/query.h"

/* joint 1 of a group's model, where update_group_target places the group's
 * target */
static float target_matrix[4][4];
JointMatrix stagelast_group_joints[] = {{1, target_matrix}, {-1, 0}};
/* groups 1 and 3 play sound 13 of BANK_STAGE_MIDI from their own entry.
 * entries 0 and 2 go unread */
Vec3 stagelast_group_sound_positions[4] = {
#include "content/stagelast_group_sound_positions.inc"
};

BoundingSphere stagelast_set21_bounds = {
#include "content/stagelast_set21_bounds.inc"
};

/* the trail emitter alternates between the two upper perches until
 * update_final_stage requests a lower one. each perch's yaw lies at the same
 * index of its angle table */
Vec3 stagelast_set21_upper[2] = {
#include "content/stagelast_set21_upper.inc"
};
Vec3 stagelast_set21_lower[4] = {
#include "content/stagelast_set21_lower.inc"
};
int stagelast_set21_upper_angles[2] = {
#include "content/stagelast_set21_upper_angles.inc"
};
int stagelast_set21_lower_angles[4] = {
#include "content/stagelast_set21_lower_angles.inc"
};

/* joint 3 of the emitter's model carries both points. update_trail_emitter
 * samples them only in its lower motion. the trail starts at world_points[0]
 * and aims at world_points[1] */
static Vec3 local_points[2] = {
#include "content/stagelast_set21_local_points.inc"
};
static Vec3 world_points[2];
static JointPoints joint_points[] = {{3, 2, local_points, world_points},
                                     {-1, 0, 0, 0}};
JointPoints *stagelast_set21_targets = joint_points;
