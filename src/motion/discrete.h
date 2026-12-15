#ifndef JGR_DISCRETE_H
#define JGR_DISCRETE_H

#include "motion/motion.h"

typedef void (*FrameRenderer)(Model *, MotionTrack **, int, int);
/* draw_motion_frame's walkers, by rotation format. each draws every node with
 * key frame of its track, without interpolating. every node takes a track,
 * and no walker reads MODEL_HIDE */
extern FrameRenderer frame_renderers[MOTION_FORMAT_COUNT];

/* draw model posed by key frame of motion, which must be below
 * motion->frames. mode is a MeshMode. draw_motion_frame returns 1. the port
 * returns 0 instead for a motion, frame or mode it can't take */
int draw_motion_frame(Model *model, Motion *motion, int frame, int mode);
void draw_angle_frame(Model *model, MotionTrack **tracks, int frame, int mode);
void draw_quaternion_frame(Model *model, MotionTrack **tracks, int frame,
                           int mode);
void draw_short_frame(Model *model, MotionTrack **tracks, int frame, int mode);
/* each applies key frame to the current matrix where active is nonzero.
 * otherwise it applies the bind pose's part, unless the model's MODEL_UNIT_
 * flag for it is set */
void frame_position(Model *model, Vec3 *keys, int frame, int active);
void frame_rotation(Model *model, Angles *keys, int frame, int active);
void frame_scale(Model *model, Vec3 *keys, int frame, int active);
void frame_quaternion(Model *model, Quaternion *keys, int frame, int active);

#endif
