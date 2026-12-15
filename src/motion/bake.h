#ifndef JGR_BAKE_H
#define JGR_BAKE_H

#include "motion/motion.h"

/* a FrameWriter writes key frame of each out track from the base and overlay
 * states. each out track's channel bits, which hold for all its frames,
 * become the channels either state's track has. out's tracks need room for
 * every channel at frame */
typedef void (*FrameWriter)(Model *, MotionTrack **, int, MotionState *,
                            MotionState *);

/* the writers bake_layers picks from, by the base's rotation format. a
 * quaternion motion takes the angle writer, which leaves its quaternion keys
 * and CHANNEL_QUATERNION bit as they were */
extern FrameWriter layer_writers[MOTION_FORMAT_COUNT];

/* write key frame of out: base at base_frame, overlaid by overlay at
 * overlay_frame. out and both motions need a track for each of model's joints,
 * all in one rotation format. out may be base. bake_layers returns 1. the port
 * returns 0 instead for a motion that is null or has no tracks or known format.
 * it returns 0 too for a frame outside its motion, or an out whose format isn't
 * base's */
int bake_layers(Model *model, Motion *out, int frame, Motion *base,
                float base_frame, Motion *overlay, float overlay_frame);
void write_angle_layers(Model *model, MotionTrack **out, int frame,
                        MotionState *base, MotionState *overlay);
void write_short_layers(Model *model, MotionTrack **out, int frame,
                        MotionState *base, MotionState *overlay);
/* out gets the overlay track's value of the function's channel if it has
 * one, else the base track's. where neither has it, out stays as it was */
void sample_position(Model *model, Vec3 *out, MotionState *base,
                     MotionState *overlay);
void sample_rotation(Model *model, Angles *out, MotionState *base,
                     MotionState *overlay);
void sample_scale(Model *model, Vec3 *out, MotionState *base,
                  MotionState *overlay);
void sample_short_rotation(Model *model, Angles *out, MotionState *base,
                           MotionState *overlay);

#endif
