#ifndef JGR_ADD_H
#define JGR_ADD_H

#include "motion/bake.h"
#include "motion/layers.h"

/* the walkers that draw and bake an additive pose, by the base's rotation
 * format. a quaternion motion takes the angle walkers, which read no
 * CHANNEL_QUATERNION key */
extern LayerRenderer additive_renderers[MOTION_FORMAT_COUNT];
extern FrameWriter additive_writers[MOTION_FORMAT_COUNT];

/* write key frame of out: base at base_frame plus overlay at overlay_frame. the
 * add_ functions below sum each channel. out and both motions need a track for
 * each of model's joints, all in one rotation format. out may be base.
 * bake_additive returns 1. the port returns 0 instead for a motion that is null
 * or has no tracks or known format. it returns 0 too for a frame outside its
 * motion, or an out whose format isn't base's */
int bake_additive(Model *model, Motion *out, int frame, Motion *base,
                  float base_frame, Motion *overlay, float overlay_frame);
void write_angle_additive(Model *model, MotionTrack **out, int frame,
                          MotionState *base, MotionState *overlay);
void write_short_additive(Model *model, MotionTrack **out, int frame,
                          MotionState *base, MotionState *overlay);
/* out gets the base track's value of the function's channel, plus the
 * overlay track's where it has one. a base track without the channel gives
 * the bind pose's part instead. the model's MODEL_UNIT_ flag for the channel
 * makes that 0 */
void add_position(Model *model, Vec3 *out, MotionState *base,
                  MotionState *overlay);
void add_rotation(Model *model, Angles *out, MotionState *base,
                  MotionState *overlay);
void add_scale(Model *model, Vec3 *out, MotionState *base,
               MotionState *overlay);
void add_short_rotation(Model *model, Angles *out, MotionState *base,
                        MotionState *overlay);
/* each applies to the current matrix what the add_ function of its channel
 * writes. scale is the exception: apply_additive_scale multiplies the base's
 * by the overlay's, where add_scale adds them */
void apply_additive_position(Model *model, MotionState *base,
                             MotionState *overlay);
void apply_additive_rotation(Model *model, MotionState *base,
                             MotionState *overlay);
void apply_additive_scale(Model *model, MotionState *base,
                          MotionState *overlay);
void apply_additive_short_rotation(Model *model, MotionState *base,
                                   MotionState *overlay);
/* draw model with the apply_additive_ transforms at each node, and the mesh
 * renderer base->mode selects. both states' track moves on by one a node, in
 * preorder */
void draw_angle_additive(Model *model, MotionState *base, MotionState *overlay);
void draw_short_additive(Model *model, MotionState *base, MotionState *overlay);
#endif
