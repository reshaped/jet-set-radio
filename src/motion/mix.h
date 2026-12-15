#ifndef JGR_MIX_H
#define JGR_MIX_H

#include "motion/motion.h"

typedef void (*MixWriter)(Model *, MotionTrack **, int, MotionState *,
                          MotionState *, float);
/* @bug the quaternion format's writer is the Angles writer, which reads no
 * quaternion keys */
extern MixWriter mix_writers[MOTION_FORMAT_COUNT];

/* each copies the keys at index in *src's tracks to frame in *out's. it goes
 * joint by joint in model's preorder. a channel the source track has is copied
 * and set in the out track. a channel it lacks is cleared there. *out and *src
 * each step past one track at every joint */
void copy_angles(Model *model, MotionTrack **out, int frame, MotionTrack **src,
                 int index);
/* @bug the original copies each child joint through copy_angles, which copies
 * no quaternion keys. the port recurses through copy_quaternions itself */
void copy_quaternions(Model *model, MotionTrack **out, int frame,
                      MotionTrack **src, int index);
void copy_short_angles(Model *model, MotionTrack **out, int frame,
                       MotionTrack **src, int index);

/* copy frame index of src to frame of out, and return 1. it returns 0 for
 * motions of two rotation formats, or a src->index of MOTION_INDEX_LIMIT or
 * more. the port returns 0 for a motion or frame out of range too */
int copy_motion_frame(Model *model, Motion *out, int frame, Motion *src,
                      unsigned index);
/* write to frame of out the pose between base at base_frame and other at
 * other_frame. weight runs from 0 for base to 1 for other. base's rotation
 * format picks the writer. at either end of weight it writes that end's motion
 * alone. a whole frame of it goes through copy_motion_frame, and between two
 * frames it mixes them. it returns 1, or what copy_motion_frame returns. the
 * port returns 0 for a format that isn't out's, and for a motion or frame it
 * can't sample */
int bake_mix(Model *model, Motion *out, int frame, Motion *base,
             float base_frame, Motion *other, float other_frame, float weight);
/* each writes frame of *out's tracks, joint by joint in model's preorder. a
 * channel that either track has is mixed and set in the out track. a channel
 * that neither has is cleared there. *out, base->track and other->track each
 * step past one track at every joint */
void write_angle_mix(Model *model, MotionTrack **out, int frame,
                     MotionState *base, MotionState *other, float weight);
void write_short_mix(Model *model, MotionTrack **out, int frame,
                     MotionState *base, MotionState *other, float weight);
/* each sets *out to one channel of a joint, mixed by weight. base_keys and
 * other_keys are the channel's keys in the two tracks. the joint's bind
 * transform stands in for a track without the channel. where the joint's unit
 * flag is set, the identity stands in */
void mix_position(Model *model, Vec3 *out, Vec3 *base_keys, MotionState *base,
                  Vec3 *other_keys, MotionState *other, float weight);
void mix_rotation(Model *model, Angles *out, Angles *base_keys,
                  MotionState *base, Angles *other_keys, MotionState *other,
                  float weight);
void mix_scale(Model *model, Vec3 *out, Vec3 *base_keys, MotionState *base,
               Vec3 *other_keys, MotionState *other, float weight);
void mix_short_rotation(Model *model, Angles *out, ShortAngles *base_keys,
                        MotionState *base, ShortAngles *other_keys,
                        MotionState *other, float weight);

#endif
