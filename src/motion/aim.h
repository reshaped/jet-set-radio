#ifndef JGR_MOTION_AIM_H
#define JGR_MOTION_AIM_H

#include "motion/motion.h"

/* step angles->x and angles->y toward delta's pitch and yaw, each by at most
 * limit, with step_angle. angles_to_vector turns that pitch and yaw into
 * delta's direction. angles->z becomes 0. a delta whose x and z are both
 * below 0.1 in magnitude leaves angles as they are */
void aim_toward_vector(Angles *angles, Vec3 *delta, int limit);
/* set the pitch and roll, angles->x and angles->z, to fit a surface with
 * that normal. the yaw stays. a normal whose y and z are both below 0.1 in
 * magnitude leaves angles as they are */
void align_to_normal(Angles *angles, Vec3 *normal);
/* set angles->y a quarter turn from normal's yaw. the facing is the
 * direction angles_to_vector gives for angles. with toward_facing nonzero,
 * angles->y takes the quarter turn nearer the facing, and with 0 the farther.
 * where the facing or normal has x and z both 0, angles->y instead moves a
 * quarter turn. it gains ANGLE_QUARTER_TURN with toward_facing nonzero, and
 * loses it with 0 */
void turn_perpendicular(Vec3 *normal, Angles *angles, int toward_facing);
/* direction gets the unit vector that angles->y turns from +Z toward +X and
 * angles->x raises toward +Y. angles->z has no effect */
void angles_to_vector(Angles *angles, Vec3 *direction);

#endif
