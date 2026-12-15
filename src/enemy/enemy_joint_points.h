#ifndef JGR_ENEMY_JOINT_POINTS_H
#define JGR_ENEMY_JOINT_POINTS_H

#include "motion/vec3.h"

/* each is the dst of one JointPoints entry, and its name gives the entry's
 * joint. motion_points and motion_render_points write the entry's src points
 * there, transformed by that joint's matrix */
extern Vec3 onishima_joint10_position;
extern Vec3 onishima_joint10_positions[2];
extern Vec3 police_bike_joint1_positions[2];
extern Vec3 patrol_car_joint1_positions[2];
extern Vec3 parachutist_joint9_positions[2];
extern Vec3 bomb_joint9_position, bomb_joint11_position;
extern Vec3 riot_police_joint9_positions[2];
extern Vec3 enemy_joint9_position;
/* the dst of scene_enemy_action_points: its point on joint 11, then its two
 * on joint 15 */
extern Vec3 trio_joint_positions[3];

#endif
