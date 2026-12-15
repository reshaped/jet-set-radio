#ifndef JGR_MOTION_WALKERS_H
#define JGR_MOTION_WALKERS_H

#include "motion/motion.h"

/* the walkers of motion.h's tables. each visits model, its siblings and
 * every joint below them, in preorder. state->track steps past one track at
 * every joint, with or without a mesh, and MODEL_HIDE doesn't stop it. the
 * point and matrix walkers count the joints in *joint the same way. they
 * stop at the end of their list */
void draw_motion_angles(Model *model, MotionState *state);
void draw_motion_quaternion(Model *model, MotionState *state);
void draw_motion_short_rotation(Model *model, MotionState *state);
void points_rotation(Model *model, MotionState *state, JointPoints **target,
                     int *joint);
void points_short_rotation(Model *model, MotionState *state,
                           JointPoints **target, int *joint);
void render_points_rotation(Model *model, MotionState *state,
                            JointPoints **target, int *joint);
void render_points_short_rotation(Model *model, MotionState *state,
                                  JointPoints **target, int *joint);
void draw_depth_motion_angles(Model *model, MotionState *state, float depth);
void draw_depth_motion_quaternion(Model *model, MotionState *state,
                                  float depth);
void draw_depth_motion_short_rotation(Model *model, MotionState *state,
                                      float depth);
void matrices_rotation(Model *model, MotionState *state, JointMatrix **target,
                       int *joint);
void matrices_short_rotation(Model *model, MotionState *state,
                             JointMatrix **target, int *joint);

#endif
