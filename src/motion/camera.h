#ifndef JGR_MOTION_CAMERA_H
#define JGR_MOTION_CAMERA_H

#include "motion/keyframes.h"

enum {
    CAM_CHANNEL_POSITION = 1,
    CAM_CHANNEL_TARGET = 0x40,
    CAM_CHANNEL_ROLL = 0x80,
    CAM_CHANNEL_ANGLE = 0x100
};

typedef struct {
    unsigned frame;
    int value;
} CameraAngleKey;

typedef struct {
    VectorKey *positions, *targets;
    CameraAngleKey *rolls, *angles;
    unsigned position_count, target_count, roll_count, angle_count;
} CameraKeys;

/* out starts as a copy of base_camera. each channel that motion->channels
 * sets takes its keys' value at frame, while frame is below its key count.
 * key i is frame i. a channel blends key floor(frame) with the next one,
 * and reads the next even where frame is whole. the target channel makes
 * direction the unit vector from the position keys' value to the target keys'.
 * it needs frame below both counts. roll and angle blend on a straight line
 * between keys. the port takes roll the short way round instead. frame must be
 * nonnegative */
void evaluate_camera(Camera *out, Camera *base_camera, KeyMotion *motion,
                     float frame);
/* out starts as a copy of camera. each channel whose keys pointer is set takes
 * its value at frame, counted from the channel's first key. from the last key's
 * frame on, the value is the last key's. before it, the value moves from the
 * key at or before frame toward the next. the next key's weight is frame's
 * distance past that key, in frames. it isn't divided by the gap between the
 * keys. so keys more than a frame apart overshoot. position and target go
 * through the current matrix, and direction becomes the unit vector from
 * position to target. roll and angle take the short way between keys. a channel
 * with a keys pointer needs a key, and frame must be nonnegative */
void sample_camera(Camera *camera, KeyMotion *motion, Camera *out, float frame);

#endif
