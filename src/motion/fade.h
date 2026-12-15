#ifndef JGR_MOTION_FADE_H
#define JGR_MOTION_FADE_H

#include "motion/motion.h"

typedef void (*FadeRenderer)(Model *, MotionState *, MotionState *, float);
/* the fade walker of each rotation format */
extern FadeRenderer fade_renderers[MOTION_FORMAT_COUNT];

/* draw model in a pose between base at base_frame and other at other_frame.
 * mode, a MeshMode, picks each joint's mesh draw. weight runs from 0, all base,
 * to 1, all other. base's rotation format serves for both motions. it returns
 * 1, or at either end of weight what draw_motion returns for that end's motion
 * alone. the port returns 0 for a mode out of range or motions of two formats,
 * and for a motion or frame it can't sample */
int draw_motion_fade(Model *model, Motion *base, Motion *other,
                     float base_frame, float other_frame, float weight,
                     int mode);
/* each draws model's joints in preorder for one rotation format. base->track
 * and other->track each step past one track at every joint */
void draw_angle_fade(Model *model, MotionState *base, MotionState *other,
                     float weight);
void draw_quaternion_fade(Model *model, MotionState *base, MotionState *other,
                          float weight);
void draw_short_fade(Model *model, MotionState *base, MotionState *other,
                     float weight);
/* each applies one channel of a joint to the current matrix. base_keys and
 * other_keys are the channel's keys in the two tracks. the joint's bind
 * transform stands in for a track without the channel. where the joint's unit
 * flag is set, the identity stands in. weight blends the two sides. with the
 * channel in neither track, the bind transform applies */
void fade_position(Model *model, Vec3 *base_keys, MotionState *base,
                   Vec3 *other_keys, MotionState *other, float weight);
void fade_rotation(Model *model, Angles *base_keys, MotionState *base,
                   Angles *other_keys, MotionState *other, float weight);
void fade_scale(Model *model, Vec3 *base_keys, MotionState *base,
                Vec3 *other_keys, MotionState *other, float weight);
/* a quaternion in only one track applies whole, whatever the weight */
void fade_quaternion(Model *model, Quaternion *base_keys, MotionState *base,
                     Quaternion *other_keys, MotionState *other, float weight);
void fade_short_rotation(Model *model, ShortAngles *base_keys,
                         MotionState *base, ShortAngles *other_keys,
                         MotionState *other, float weight);

#endif
